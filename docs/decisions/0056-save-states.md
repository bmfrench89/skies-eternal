# 0056: Save states are the game's memory, for the build that made them

Status: accepted for 2.0 (2026-12-23)

Endymion asked for true save states for 2.0, and chose a quick slot plus numbered slots over a
quick slot alone or states for tests only.

**Decision.**

1. **A state is a copy of memory, not a list of the game's facts.** Between two frames the game
   holds nothing on the stack that it needs again, so its memory, and what the port keeps for it,
   is all of it. Writing the game's objects out field by field would survive an update, but there
   are thousands of kinds, and one forgotten field is a crash somewhere else.
2. **So a state loads only in the build that saved it,** and says so. The game's own saves are what
   carries over. The program's own id decides, not the version's name.
3. **The program lies where it lay, or its pointers are corrected.** On Linux and Windows a word of
   the game's memory in the program's old range is a pointer. On macOS that is not safe, so the
   program starts itself again at once without address randomisation, unless save states are off.
   On Android a small library loads the game's at a fixed address.
4. **Each source saves its own part** with one function for both directions. A variable a feature
   carries from frame to frame lies between `kept_begin.h` and `kept_end.h`; a new feature that
   keeps something elsewhere needs a function of its own.
5. **On by default, and nothing until it is used.** Off in replays, so an unattended run never
   stops at the screen of slots.
6. **The file is packed with zstd level 3** on a thread of its own, with a checksum: 25 MB for
   160 MB, in 0.4 s. Higher levels save little more.

**Cost.** Every new feature with state must be added (the development notes, "Adding a
feature"). A state from 2.0 is of no use to 2.0.1.
