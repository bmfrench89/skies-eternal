//! The launcher in the game's window (docs/launcher.md): when the game starts without `--disc` (a
//! double-click, or Android, where there is no command line) or with `--launcher`, it opens before
//! anything of the game runs, and turns the player's choices into the command line the game then
//! starts with, exactly as if it had been typed. The choices are kept in launcher.ini in the
//! port's own folder, and a soft reset restarts the process with the command line the launcher
//! made, so the launcher shows once a session.
//!
//! `system` is everything here that calls C. The game calls `entry`.

mod bindings;
mod dreamcast;
mod entry;
mod finding;
mod game;
mod in_game;
mod job;
#[cfg(feature = "new-version")]
mod new_version;
mod second_disc;
mod system;
mod touch;
