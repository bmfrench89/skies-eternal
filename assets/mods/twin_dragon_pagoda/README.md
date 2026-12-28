# Twin Dragon Pagoda

**Twin Dragon Pagoda** by bmfrench89: a three-floor dungeon in the upper sky for *Skies of
Arcadia Legends*, above Yafutoma. Made for Skies Eternal; its home is
https://github.com/bmfrench89/skies-eternal. The plan, and what each step added, are in
the fork's `docs/twin-dragon-pagoda.md`.

## Turning it on

The game puts this mod in your scripts folder's `mods/` turned off. Turn it on in the launcher
(Mods, Installed mods). The mod holds no game data: all its rooms are its own, made from nothing.

## Before you go

- **When:** once the Delphinus can fly above the high clouds. The fights are made for a party of about level 36
  on the first floor to 42 on the roof, and they rise with yours if it is stronger.
- **What to bring:** crystals that heal the whole party and some that raise the fallen, and Moon Stones of every
  colour: most of the guardians take one of them badly. The Moon Font on the third floor heals and saves.
- **How long the fights are:** a party of level 38 that only attacks and heals wins the six guardians' fights in
  8 to 19 rounds and the twins' in 34. S-moves, and guarding when a guardian gathers himself, make them shorter.

## What it adds

- **The way in** (version 22), `islands.lua` and `files/field/isle362.mld`: the pagoda stands on a rock of its
  own in the sky, high over the clouds south of Yafutoma. Once the Delphinus can fly above the high clouds,
  take her up there and to the end of the pier. The name comes up, and A lands. The first time you
  land at Yafutoma with such a ship, a line says where to look. `events/add/me099.lua` holds the landing and
  the way back.
- **Route 362, all 26 rooms**: the dock (362a), the Hall of Lanterns (362b to 362i), the Wind
  Galleries (362j to 362q), the Storm Sanctum (362r to 362y) and the summit (362z). `mod.txt` names
  the route Twin Dragon Pagoda for the save list and the second screen. Only a room's script file is
  still a copy of one on your disc (`files/field/*.sct.from`): the game loads it with the room,
  and the mod's own script plays in its place.
- **The dock** (version 14), `files/field/a362a.mld`: the ship lies on her lines at the end of a pier,
  with her windows lit. The pier leads under a torii of white stone onto a floating rock, and the
  long stair goes up from there to the Great Gate. On the first arrival the camera looks up at the storm
  over the pagoda's roof. It is gone once the twin dragons have fallen, and a round stone in the east
  then leads straight up to the summit and back. An old tablet in the west says which wing is which.
- **The Great Gate Hall** (362b, version 6), `files/field/a362b.mld`: the first room of the mod's
  own, an L-shaped hall made in Blender with its own floor to walk on. Red columns lead from the
  great gate to the seal door, a gold and a silver dragon coil round the last two, and an east
  wing ends at a round window over the pond. The doors to the two wings, the lantern lift and the
  spring each stand where they are touched, the camera follows as you walk, and you come in at
  the door you came through.
- **The first floor** (version 10), `files/field/a362c.mld` to `a362i.mld`: its seven other rooms are
  the mod's own too. In the Lantern Corridor four stone lanterns want lighting in the order of the
  year, and a poem on the wall says how; until then a charmed rope holds the Gold Shrine's doors.
  The Gold Shrine has the oni's ring of great drums, the Silver Shrine the maiden's mirror under
  the moon, and in each the scale lies on the altar until its guardian is beaten. The Koi
  Garden is out under the stars, with a red bridge, a pond and a waterfall with a secret; there are a
  storeroom and a hall with the great stair. A chest stands open once you have emptied it.
  `tools/mods/twin_dragon_pagoda/build_rooms.py` makes these and all the other rooms from nothing.
- **The second floor** (version 11), `files/field/a362j.mld` to `a362q.mld`: eight more rooms of the
  mod's own. Gusts sweep the Outer Gallery and carry you back unless you shelter behind its
  gold screens, and a great drum in the north tower can still them. Then the rope bridge to the
  Bell Garden can be crossed, where five bells want ringing in the order a tablet in the Hall of
  Scrolls gives before the Tengu Lord comes. Snow falls through the roof of the Silver Shrine, a broken
  dragon lies in the Collapsed Hall beside the hole down to the Koi Garden, and two flights of stairs
  lead up from behind the second Twin Seal Door.
- **The third floor** (version 12), `files/field/a362r.mld` to `a362y.mld`: the last eight, under the
  storm. A maze of pillars has the floor's middle. In the west, lightning strikes the three bronze plates of
  a bridge in turn; a plate hums before its bolt, and the straw between them is safe. Behind it are
  the thunder kirin's altar and a cracked wall. In the east, three pools in the rain bar the way to
  the mist serpent, and their wheels want turning in the right order. Moonlight falls through the roof
  into the Moon Font, and the twins' tails hang over the opening until they are beaten.
- **The summit** (version 13), `files/field/a362z.mld`: the court on the roof, in the storm. Kinryu lies over
  the broken rail in the west and Ginryu in the east, with a charmed rope before each, and the smoke of the
  censer in the middle calls them. When they have fallen the rain stops, the sky clears under the
  Blue Moon, and the Dragon Pearl shines on its altar until Aika takes its move. A round stone in
  the south-east then leads straight back to the dock.
- **The Moon Court** (version 7), `files/battle/s200.sml` and `s200.sst`: the seven fights have a
  place of their own, an eight-sided court on the pagoda's roof, open to the sky. The twin
  dragons chase the pearl in its floor, the Blue Moon hangs between the two columns they coil
  up, and paper lanterns drift over a sea of clouds with islands in it, past the rail.
  `tools/mods/twin_dragon_pagoda/build_court.py` makes it from nothing.
- **The way up**: each floor's Gold wing (west) and Silver wing (east) end at an altar with a
  dragon scale; a floor's two scales open its Twin Seal Door. The lantern lift joins the
  Great Gate Hall and the Moon Font once the Moon Font is reached, a hole in the second
  floor drops to the Koi Garden, and the Moon Font heals and saves.
- **The guardians and the twins** (version 3), `enemies.lua`: each altar's guardian must be
  beaten for its scale and the chest behind it, and Kinryu and Ginryu wait on the summit.
  The seven fights share one story battle row (255); the altar sets its fight's flag and
  the row picks the fight by it. Each fighter has its own body (below), its own stats, rated for
  the floor and the party's level, and its own AI:
  Ikazuchi's drum roll, Utsusemi's turning mirror, Hayate's crows, Shirasagi's lullaby,
  Raikirin's charged bolt and storm mantle, Kiri-orochi's mist shades, and the twins'
  (below). Kiri-orochi's shades, Hayate's crows and Kinryu are called back into a fallen one's place with
  the row's `summons_fill_fallen` option. With a second screen, the element chips show what each one resists
  as the round begins. A save made before version 3, which already holds the scales, can still fight all six
  guardians.
- **Ikazuchi, the Thunder Oni** (version 16) has a body, motions, lights, cameras and four moves of his
  own: `files/bchara/mg302.mld`, `files/beff/f050001ae.mlk`, his action records and scenes in
  `effects/bchara/`, and `tables/guardians.lua`. `tools/mods/twin_dragon_pagoda/build_guardians.py`
  makes his model, starting from clay that Blender turns into a skin. When he beats his drums, guard:
  the thunder comes in the next round.
- **Utsusemi, the Mirror Maiden** (version 17) has the same of her own, and nine moves:
  `files/bchara/mg303.mld`, `files/beff/f050001af.mlk`. The moon in her mirror is the stone she turns
  away in that round, and the colour of the beam she answers with.
- **Hayate, the Tengu Lord** (version 18) and his two crow tengu have the same of their own, five moves
  between them: `files/bchara/mg304.mld` and `mg305.mld`, `files/beff/f050001b0.mlk` and `f050001b1.mlk`.
  While both crows stand a whirlwind goes round him and little harms him; he calls a fallen one back.
- **Shirasagi, the Snow Heron** (version 19) has the same of her own, and four moves:
  `files/bchara/mg306.mld`, `files/beff/f050001b2.mlk`. A halo behind her head says that she will sing
  someone to sleep. Wake that one in the next round, for in the third she strikes who still sleeps with
  all she has. Silence stops the song, and the feathers on her back say how often she can still heal.
- **Raikirin, Herald of Kinryu** (version 20) has the same of his own, and five moves:
  `files/bchara/mg307.mld`, `files/beff/f050001b3.mlk`. When his horn catches a bolt and holds it, heal or
  guard: in the next round it goes through one of you. Below half his HP he puts the storm on like a cloak.
  From then on yellow hardly harms him and green harms him most.
- **Kiri-orochi, Herald of Ginryu** (version 21) and his two mist shades have the same of their own, five
  moves between them: `files/bchara/mg308.mld` and `mg309.mld`, `files/beff/f050001b4.mlk` and
  `f050001b5.mlk`. While all three stand they breathe on the whole party together. Mist that runs from his
  jaws says that he will call a fallen shade back in this round. The shades are light: when both are down he
  is alone for a round.
- **Kinryu and Ginryu** (version 15) have bodies, motions, moves, lights and cameras of their own:
  `files/bchara/mg300.mld` and `mg301.mld`, their action records and scenes in `effects/bchara/`,
  their lights in `files/beff/f050001ac.mlk` and `f050001ad.mlk`, and seven moves in
  `tables/twin_dragons.lua`. `tools/mods/twin_dragon_pagoda/build_twins.py` makes the models from
  nothing. Ginryu heals the two of them and calls a fallen Kinryu back once, with part of his HP, so
  it matters which of them falls first.
- **The Dragon Pearl** (version 7): once the twins have fallen, the pearl on the roof's altar
  teaches Aika a new S-move, which costs 28 SP and strikes every enemy. A gold and a silver
  dragon rise beside her, wind round the pearl, sweep through the enemies twice and close into
  a ring, and the pearl falls. The move is `tables/dragon_pearl.lua`, its scene is in
  `effects/bchara/`, and its models and cameras are in `files/beff/d240630000.mlk`, which
  `tools/mods/dragon_pearl/build.py` makes from nothing. With the mod turned off the move is
  not listed, and the save keeps it.

The rooms' scripts and lines are written by `tools/mods/twin_dragon_pagoda/gen_rooms.py`
from one table; edit the table and run it again rather than editing the rooms. Its flags are
0xD00 to 0xD3F (`assets/mods/README.md`).

Random battles come in nine rooms (version 24), on the way between the guardians and never where there is a
puzzle. Who comes is copied from your own disc: Yafutoma's warriors on the first floor, what lives in water in the
garden, and what floats and sparks further up. `tools/mods/twin_dragon_pagoda/encounters.py` has the table.
