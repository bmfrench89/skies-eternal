# 0057: The launcher's options open over the stopped game

Status: accepted for 2.0 (2026-12-24)

KaraiDan asked for the launcher's options inside the game, for a Steam Deck in Game Mode, where going
back to the launcher means leaving the game (itsendymion/skies-eternal#2). Endymion wants it in 2.0.

**Decision.**

1. **The launcher's own pages, not a second menu.** The cheats menu gets an Options line, and the same
   Rust screen draws over a dimmed picture of the game, which is held as the save states' slots hold it.
   A new option appears in both places from its one row in `options.rs`.
2. **Options change in place.** Starting the game again with a save state around it would have covered
   everything at once, but takes seconds, loses the music's place and doesn't work on Android. Almost
   every feature already read its setting each frame; the rest learned to turn off as well as on.
3. **One table for the start and for the game.** `src/features/options/options.c` gives each option's
   flags one function that sets it from a whole command line. The start runs the rows whose flags are
   given; the game runs the rows whose flags differ. The command line stays the one place that says how
   the game is set up, and is what a soft reset starts again with.
4. **Between two frames, and only then.** The changes wait until the pages close, with the scene's list
   drawn and the renderer done, so none lands under a frame half drawn.
5. **What is read once waits, and says so:** the renderer, the voices and the title logo.
6. **Recordings hold the changes, not the page.** A replay sets the option at the recorded frame.

**Cost.** A feature may no longer assume its option is fixed for the run: what it makes ready at the
start (a font, a table) it must also make ready when the option comes on later.
