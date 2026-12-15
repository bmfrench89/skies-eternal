# Yafutoma and the Valuan Armada

The stretch Endymion played in session 37 (2026-11-17): the three fights against the
Tenkou on Yafutoma's stone bridges, the boarding of a Valuan ship, its battles
(soldiers on deck, Red Guards, then Muraji), and two ship battles, against Vigoro's
Draco and against Bluheim, the blue Gigas. Everything here comes from runs of the port
(the session's replay, soaks with random battles on, guard-only fights) and from Dolphin
running the same fights, unless it says otherwise.

## The route

| Port frames (session 37, as played) | Route (`0x80311AC4`) | What happens |
|---|---|---|
| 754 – 21,033 | `0x14` | Yafutoma's stone bridges. No encounter zone, so no random battles. The three Tenkou fights. |
| 21,033 – 24,188 | `0x63` | The world map, zone 6. |
| 24,188 – 34,641 | `0xF7`, `0x79` | Yafutoma and Armada scenes, and the soldiers on deck. |
| 34,641 – 42,078 | `0x23` | Inside the Valuan ship: zones 1 and 2. The Red Guards and Muraji. |
| 42,078 – 44,190 | `0x212` (530) | Ship battle against the Draco. |
| 50,778 – 52,786 | `0x213` (531) | Ship battle against Bluheim. |
| after | `0xE8`, `0x13`, `0x22`, `0x62`, then `0x63` | Scenes with no zones, then the world map again (69,097). |

A ship battle has its own route number, 500 and up; the two here are consecutive.

## The scripted battles

Every on-foot battle of the session (played with random battles off) is an event battle from `battle/epevent.evp`,
started by the script through `fn_800C1A34` (the request words are in
[random encounters](random-encounters.md)). The battle publishes its event id twice
in the halfwords at `lbl_803097F0` and its stage in `lbl_803097F4`. The script posts
its request about 47 frames before the battle's first frame.

| Battle | Event | Stage | Request (frame) | Battle (frame) |
|---|---|---|---|---|
| Tenkou, first | `0x38` | 76 (`0x4C`) | 1,387 | 1,434 |
| Tenkou, second | `0x39` | 76 | 4,037 | 4,084 |
| Tenkou, third | `0x3A` | 76 | 5,749 | 5,796 |
| Soldiers on deck | `0x26` | 67 (`0x43`) | 33,074 | 33,121 |
| Red Guards | `0x41` | 68 (`0x44`) | 35,767 | 35,814 |
| Muraji and soldiers | `0x17` | 69 (`0x45`) | 38,546 | 38,593 |

The three Tenkou fights share a stage, an octagonal stone platform among the
bridges. Each later stage is a room of the ship.

### The Tenkou

Blue-and-orange ninjas with cyan blades, in groups. In guard-only fights (the party
held at full HP, `--invincible-from` and `roam guard`) they used Attack, **Power
Potion** (a blue burst of rays on the drinker), **Sacres Crystal** (a green circle on
the floor and a heal of 1000), Counter Attack and Critical Hit, and one cast a fire
spell that fills the screen with a red-orange ring. Dolphin draws all three fights the
same, frame for frame (mean difference 3 to 6 until the battles' random rolls part).

At the victory pose Vyse's sword leaves a red translucent trail. It looks like a
leftover from a frame that wasn't cleared, but Dolphin draws the same trail: it is
the retail sword trail.

### The soldiers on deck

Green-armoured soldiers with curved blades, many at once, on the Valuan ship's deck.
They use Attack, **Wind Slash**, **Counter Stance**, Counter Attack and Critical Hit.
Dolphin following Endymion's recording (2026-11-17) drew the fight's first 1,400 frames
with the same soldiers, moves and camera, about 120 frames behind the port; past that
the two fights' rolls had parted.

### The Red Guards

Squat red-armoured guards with swords in a grey steel hold. Besides Attack, Counter
Attack and Critical Hit they throw a **Grenade**: the camera climbs out of the room
until the hold is a lit box seen from outside, with nothing drawn around it (black),
and a column of fire rises from the blast with the damage over the party. Some
frames catch the flash, which washes the whole screen white or beige. The black around
the room looks like a missing skybox, but Dolphin draws the Grenade the same way: given
the same battle request at the same frame (the five request words, posted at frame
3,500 in both), it showed the same lit box over black with the same column of fire,
over and over as the guards kept throwing (2026-11-17).

### Muraji

Muraji, in a green and orange robe, fights on a red carpet in the ship's command
room with green-armoured soldiers. Each of his spells starts with the purple casting
pillars any spell has. He casts **Increm** (a dark stage with a red-orange ring),
**Quika** (a blue circle with four rising blades), **Wevlum** (a white-blue blast
over the party) and **Sacres** (a heal on himself); the soldiers use **Wind Slash** (a
fan of orange arcs along the floor), **Counter Stance**, Counter Attack and Critical
Hit. Dolphin, given the same request at the same frame, started the battle on the same
frame and drew it identically until the two fights' random rolls parted (frame 3,860,
about 300 frames in); after that it showed every one of these moves with the same
effects.

## The ship battles

Both ship battles are fought from the Delphinus, whose cannons are the Yamato Spirit
(the main cannon, greyed out until its turn comes), the Serpent Torpedo and the 5"
Cannon. Until e30bf5dd (2026-11-17) the port read every ship battle's enemy AI rules
(`field/r%03d%c.tec`) in the wrong byte order, so no rule matched and the enemy ships
fired the wrong moves; what follows is from runs on that fix, driven with the ring
held on Attack and the party invincible
(the development notes).

- **The Draco (Vigoro).** Vigoro taunts before the first round and again between
  phases. The Draco fires the **Draco Cannon**, the **Piercing Torpedo** and its
  **Secondary Cannon**. Driven from frame 42,078, it sank at about 51,900; the results
  screen (two level-ups) and the sinking scene ("Belleza!") follow. Endymion's own
  presses, with `--easy-battles` as he played, end the battle at 44,126.
- **Bluheim.** The blue Gigas rises over Yafutoma's mountain with rainbow-sheened wings.
  Its moves are **Phoenix Ray** (lightning from a cloud, beams of light, blasts that
  wash the screen white, then fire on the Delphinus), **Blue Lightning** (a white flash,
  then a strike of 4,440 in one run) and, later in the fight, **Blue Winds**: the sky
  goes dark round the mountain, lightning runs along Bluheim's wings, then the sky
  turns red-orange behind it with a sun and lightning. A C! turn offers Vyse the
  S-Cannon. Driven from 50,778, the fight was still going 12,000 frames later. Endymion's
  own presses no longer finish it by frame 53,000: he played it on the build before
  the fix, against the wrong moves, so his recording is out of step with the fight
  from the first round.

Neither ship battle has been compared with Dolphin on the fixed build: a Dolphin
following the session could not get past the soldiers on deck (see the notes below),
and ship battles cannot be requested the way the on-foot ones can (a save can jump to
one by its map's name, the development notes).

## Notes for testing here

- A script battle's request is already posted 47 frames before the battle. A request of
  our own posted inside that window waits behind it, and if the script's battle never
  ends (a guard-only fight), ours never starts. Post a requested battle during free
  walking, well away from a scripted one (frame 3,500 here, which started at 3,549).
- `roam N guard` cannot drive a ship battle: it presses A on the cannon list, and A on
  a greyed cannon does nothing, so the battle stalls on the first turn that offers
  the Yamato Spirit. Hold the ring on Attack and cycle A, Down × k, A so each crew
  member picks a different cannon.
- A soak started inside a cutscene stretch moves the story on: `roam` presses A when it
  has no control, which turns the scene's pages. Session 37's soak started at frame
  21,200 on the world map sailed into Yafutoma and onto the ship's deck.
- Following session 37 in Dolphin with `--easy-battles` stops dead in the soldiers'
  fight on deck (lessons-learned.md, 2026-11-17), and without it the fight runs for
  thousands of frames, so a Dolphin follow cannot reach the ship battles from the
  bridges.
