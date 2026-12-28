# 0059: 2.0's drawing is the default on 2.0's branch

Status: accepted for 2.0's branch (2026-12-25). Main keeps 1.x's drawing. Endymion decides when 2.0
goes to main, and has kept it on its branch until then.

Decision 0054 kept the scene path off until the pictures drawn from it equal today's.

**Decision.**

1. **The scene path is on in every build of the branch**, on every tick, with the items drawn together
   before the deferred lists (flush=tick), true half-way poses for smooth motion (poses=1) and
   what lies out of sight left out (unseen=1). These are the settings every fault was looked for with.
2. **`SKIES_SCENE=0` draws as 1.x does.** It stays, to compare with and to tell a fault of 2.0's drawing from
   one of the game. `SKIES_SCENE="name=value,..."` now changes parts of the default, not of the old
   prototype (gx, world map only).
3. **The counts are logged only when asked for** (`stats=<ticks>`).

**Consequences.**

- The replay suite plays 2.0's drawing unless its environment says `SKIES_SCENE=0`; against main it still has to give the
  same random stream and the same pictures.
- What is new in 2.0 (things known by name from tick to tick, moved, hidden or slowed apart) can count on the
  scene being there, but must still leave the game as it is without it.
