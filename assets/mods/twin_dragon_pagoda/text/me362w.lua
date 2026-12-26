-- text/me362w.lua: the Twin Dragon Pagoda's 3E Rain Garden, the mod's own lines.
-- Written by tools/mods/twin_dragon_pagoda/gen_rooms.py.
return {
  k4000 = { speaker = [[Back to the Hall of a Thousand Pillars?]], "[Go.]\\n[Stay.]\\e" },
  k4600 = { speaker = [[Wade on to the Silver Altar?]], "[Go.]\\n[Stay.]\\e" },
  k4601 = { "\\h(\x81@)Rain\x7Ffills\x7Fthree\x7Fstone\x7Fpools,\x7Fand\x7Feach\x7Fspills\\ninto\x7Fthe\x7Fone\x7Fbelow\x7Fit.\\e" },
  k4601_after = { "\\h(\x81@)The\x7Fpools\x7Fare\x7Fempty.\x7FRain\x7Fruns\x7Foff\x7Falong\\ntheir\x7Fbeds.\\e" },
  k4602 = { speaker = [[Turn the wheel of the upper pool's gate?]], "[Turn\x7Fit.]\\n[Leave\x7Fit.]\\e" },
  k4602_dry = { "\\h(\x81@)The\x7Fupper\x7Fpool\x7Fruns\x7Fdry.\x7FThe\x7Fway\x7Fthrough\x7Fthe\\nbeds\x7Fis\x7Ffree!\\e" },
  dry = { "\\h(\x81@)The\x7Fgate\x7Fis\x7Fup,\x7Fand\x7Fthe\x7Fpool\x7Fis\x7Fempty.\\e" },
  full = { "\\h(\x81@)The\x7Fpool\x7Fbelow\x7Fis\x7Ffull.\x7FThe\x7Fwater\x7Fwells\x7Fback,\\nand\x7Fthe\x7Fgate\x7Ffalls\x7Fshut.\\e" },
  k4603 = { speaker = [[Turn the wheel of the middle pool's gate?]], "[Turn\x7Fit.]\\n[Leave\x7Fit.]\\e" },
  k4603_dry = { "\\h(\x81@)The\x7Fmiddle\x7Fpool\x7Fruns\x7Fout\x7Fthrough\x7Fthe\x7Flowest\\none's\x7Fbed.\\e" },
  k4604 = { speaker = [[Turn the wheel of the lowest pool's gate?]], "[Turn\x7Fit.]\\n[Leave\x7Fit.]\\e" },
  k4604_dry = { "\\h(\x81@)The\x7Flowest\x7Fpool\x7Fruns\x7Fout\x7Finto\x7Fthe\x7Fgutter\\nwith\x7Fa\x7Froar.\\e" },
}
