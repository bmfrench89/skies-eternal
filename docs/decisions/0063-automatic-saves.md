# 0063: Automatic saves come in pairs, in places of their own

Status: accepted for 2.1 (2026-12-29)

Endymion asked for automatic save states in 2.1, and agreed to have automatic saves of the ordinary
kind beside them.

**Decision.**

1. **Both kinds, at the same moment.** A state puts everything back as it was but stops loading when
   the game is updated (decision 0056). A save as the game's own menu writes it carries over. One
   without the other would fail somebody.
2. **Three of each, in places of their own.** The states are `auto1.state` to `auto3.state`, a column
   of their own on the screen of slots; the saves are `SA_LEGENDS.098` to `.100`, past the player's
   98, on a page of their own called "Automatic". A new one replaces the oldest of its three. Three,
   so that one made in a bad spot (just before a boss, say) doesn't cost the ones before it. The
   player can load and delete them but never save there, so nothing the player made is ever replaced.
3. **Continue opens on the newest save, the automatic ones included.** After a crash, or a session
   that ended without a save, theirs is the page wanted, and nobody would look for a page they have
   never heard of. A player who saved before stopping sees their own page as before, because their
   own save is then the newest. Saving never shows the page.
4. **Only where the player could save anyway.** The test is `--save-anywhere`'s: free control in the
   field or on the world map (decision 0017). A battle, an event or a menu has no automatic save, so
   none can hold the game in the middle of something an ordinary save couldn't come back to.
5. **When nobody is steering.** Taking a state stopped the game for 25 to 130 ms, and still does for 8 to 20
   (save-states.md, "The time it takes"). So it is taken as the
   controls come back after a battle, a menu, a talk or a new scene, or when nothing has been touched
   for two seconds: 3 minutes after the last one in a new place, 5 in the same place. The player's own
   save, and going back to a save or a state, start the wait again. Nothing pressed since the last one
   means nothing to save: a game left alone for a quarter of an hour would otherwise fill all three
   with the same moment (seen in the first run on the Mac). The mouse on the camera counts as a stick
   does, though the pad's records don't show it.
6. **One switch.** `--auto-save`, off on the command line so that recorded sessions replay as
   recorded, on in the launcher ("Automatic saves"). With save states off only the saves are made, and
   without `--save-files`, whose list has the page, only the states.

**Left out.** Saving on a timer alone (it would land in the middle of a turn or a jump), a shorter
wait (each state is 8 to 30 MB written to the disk), and settings for the waits or the number kept:
nobody has asked, and `SKIES_AUTO_SAVE` has them for tests.
