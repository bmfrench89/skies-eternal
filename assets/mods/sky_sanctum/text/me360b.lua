-- text/me360b.lua: Sky Sanctum's Sanctum Core, the mod's own lines.
return {
  welcome = { "\\h(\x81@)The\x7Fair\x7Fhums\x7Fwith\x7Fold\x7FMoon\x7FStone\x7Fpower.\\n[Sanctum\x7FCore.]\\e" },
  crystal = { "\\h(\x81@)The\x7FRestoration\x7FCrystal\x7Fglows\x7Fsoftly.\\nYour\x7Fparty's\x7FHP\x7Fand\x7FMP\x7Fare\x7Frestored.\\e" },
  chart = { "\\h(\x81@)A\x7Fstar\x7Fchart\x7Fof\x7Fthe\x7Fsix\x7FMoon\x7FStones.\\nLines\x7Fjoin\x7Fthem\x7Fin\x7Fa\x7Fring\x7Faround\x7Fthe\x7FSanctum.\\e" },
  ring = { speaker = [[Six moons glow on the chart. A stair of light leads down.]], "[Descend\x7Fto\x7Fthe\x7FSix-Moon\x7FRing.]\\n[Stay.]\\e" },
  tome = { "\\h(\x81@)An\x7Fold\x7Ftome:\x7F'The\x7FWarden\x7Fshifts\x7Fits\\nMoon\x7FStones\x7Fas\x7Fits\x7Fstrength\x7Ffades.'\\e" },
  conduit_sealed = { "\\h(\x81@)A\x7Fsealed\x7Fcelestial\x7Fconduit.\\nDefeat\x7Fthe\x7FAether\x7FWarden\x7Fto\x7Fopen\x7Fthe\x7Fway\x7Fup.\\e" },
  conduit_open = { speaker = [[A stairway of Moon Stone light opens above.]], "[Climb\x7Fto\x7Fthe\x7FAether\x7FPinnacle.]\\n[Stay.]\\e" },
  warden = { speaker = [[Aether Warden]], "Intruders\x7Fof\x7Fthe\x7Fsky...\\nwitness\x7Fthe\x7Fshifting\x7FMoon\x7FStones!\\e" },
  rematch = { speaker = [[Challenge the Aether Warden again?]], "[Challenge\x7Fagain.]\\n[Step\x7Fback.]\\e" },
  victory = { "\\h(\x81@)The\x7FAether\x7FWarden\x7Fhas\x7Fbeen\x7Fvanquished!\\nThe\x7FSky\x7FSanctum\x7Fresonates\x7Fin\x7Fpeace.\\e" },
  leave = { speaker = [[Leave the Sanctum Core?]], "[Go\x7Fback\x7Fto\x7Fthe\x7FAntechamber.]\\n[Stay.]\\e" },
}
