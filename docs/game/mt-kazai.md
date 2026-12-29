# Mt. Kazai

The Yafutoma dungeon Endymion played in session 36 (2026-11-17), and its boss. Everything
here comes from runs of the port (the session's replay, soak runs with random battles
on, and a guard-only boss fight) and from Dolphin running the same route, unless it says
otherwise.

## The dungeon

- The whole dungeon is one route, `0x79` (the route word `0x80311AC4`); the session
  loads into it from the Mt. Kazai save (frame 956) and stays in it until after the boss.
- Its floors use six encounter zones: 1 to 5 and 7 (the zone byte `0x8034740E`;
  [random encounters](random-encounters.md)). Zones 1 and 2 alternate room by room in
  the stone halls at the start; 3 and 4 are the ice caves; 5 is the flooded hall before
  the boss; 7 is the ledge by the boss's lake.
- The diving-suit stretch (Vyse in the yellow suit and helmet, walking under water) has
  no zone at all, so no random battles: a soak that roamed into it from zone 4 walked
  20,000 frames without one. The lake beyond the boss (the room past the teleporter after
  the fight) has none either.
- Soak battles here met Slithar, Crybeast, Gelooper and others, casting Sleepara, Pyrun,
  Quika and Magic?, using Counter Attack and Critical Hit, and fleeing with Run.
- All of the dungeon's random battles in the soaks used battle stage 39 (`0x27`, the
  third of the words published in `lbl_803097F0`); the formations met in the ice caves
  were 0, 19, 21, 23 and 24.

## Damyun

A spiny, urchin-like enemy of the ice caves (in formations 19, 21, 23 and 24) casts
**Damyun** on the party. It is the most startling effect in the dungeon, and Dolphin draws
it the same way, phase for phase and at the same frames (formation 23 requested in both
from the same spot, 2026-11-17; the flat stage's frames differ by a mean of 0.8):

1. The screen goes black, then opens on a sky of purple and white clouds over a brown
   ring, about 80 frames.
2. A flash washes it pale pink, then yellow-white, and a pink burst rises from the party.
3. For about 90 frames the whole screen is one flat colour, (150, 0, 150), with the
   party drawn over it as pink silhouettes inside a ring of pink smoke.
4. It fades back to the battle with a purple tint, and a status icon appears over a
   party member.

The flat magenta looks like a missing texture, but it is the effect's own fill: Dolphin's
frames have the same value.

## The boss

- It lies in the lake below a lift. From the save point, Vyse rides the lift down (about
  180 frames), walks to the door at the far end (z about -188), and the next room's
  scene starts: the boss rises out of the water as a ring of spikes (about 300 frames
  from the door), then the battle begins.
- Its name never showed in the captures (the party only guarded, and names show while
  targeting), and enemy names are not plain text on the disc, so it is unnamed here.
- In the guard-only fights it used **Wevlen** (a storm over the whole party: a dark cloud,
  funnels and streaks), **Steelskin** (on itself), **Sacrulen** (a heal on itself), an
  ice-breath Attack on one member, and Counter Attack. Once its first turns are done it
  casts Steelskin nearly every turn.
- **Why Steelskin:** the first line of its program asks whether the party's Spirit gauge is
  full, and orders Steelskin when it is. Nothing gets through that: in a New Game+ fight on
  2026-12-25 every attack, S-move and spell of a round with it up took 0, 16 spells among
  them. A party that only guards or attacks never spends its Spirit, so the
  gauge stays full. The gauge counts what a move costs once the move is done, and refills at
  the end of the round, so a round's spending has to beat the refill to hold it off.
- **Steelskin** plays in phases: a light flashes behind the boss, a blue sphere closes
  round it, turns white, shatters into shards, settles back to a blue sphere, and leaves
  the boss dark and streaked like polished steel for the rest of its turn. The dark look
  is the effect, not a lighting fault: Dolphin draws it the same.
- **Sacrulen** starts with the purple casting pillars any spell has, then a green circle
  spreads under the boss and a yellow-white burst heals it (shown as 0).
- The battle camera picks among several angles for each action, at random. Two runs with
  the same seeds made the same choices of move, in the same order, but after the first
  round showed them from different sides, with different damage rolls (415/416/517
  against 520/421/416 for the same Wevlen): the battle's random numbers part even when
  its decisions don't (lessons, "Random battles need the port's
  seeds").
