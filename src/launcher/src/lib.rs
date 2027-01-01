//! The launcher of Skies Eternal 2.0 (docs/launcher.md): its options and the command line they make, the saved settings, the mod
//! list, the release notes, the screen, and the host that runs it in the game's window. Two features
//! keep back what calls the C++, which whoever turns them on has to link: `screen` (aurora's Dear
//! ImGui, through `c/imgui_layer.cpp`, and the cutscene list, src/features/scenes/scene_list.c) and `host` (SDL, aurora and the port, through
//! `c/host_layer.cpp`). The rest needs nothing. `new-version` adds the notice of a newer version, which
//! Android's build leaves out (docs/launcher.md, "New versions").
//!
//! The 1.x releases keep the C++ launcher this was moved from, so an option added there is added
//! here by hand (docs/launcher.md, "The move to Rust").
//!
//! Setting values, arguments and folder names are bytes, not `str`: a path on Linux need not be
//! UTF-8, and the launcher has to hand it on as it was.

#[cfg(all(feature = "new-version", target_os = "android"))]
compile_error!("the Android app never goes online: build it without new-version (cmake/SkiesRust.cmake)");

pub mod controls;
#[cfg(feature = "host")]
pub mod host;
#[cfg(feature = "screen")]
pub mod imgui;
pub mod mods;
pub mod notes;
mod options;
pub mod paths;
pub mod rules;
#[cfg(feature = "screen")]
pub mod scenes;
#[cfg(feature = "screen")]
pub mod screen;
pub mod script;
pub mod settings;

pub use options::{Choice, Deck, Kind, Opt, Platform, SEEN_VERSION, SHOW_EVERY_TIME};
pub use mods::Language;
pub use rules::{Config, Launcher};
pub use settings::{BaseArgs, Settings};

/// Lines the lookout calls down while the launcher is open.
pub const LOOKOUT_LINES: [&str; 10] = [
    "Lookout reports clear skies and a light breeze off the Blue Moon.",
    "Rigging checked twice. Mostly.",
    "Charts updated. Several islands have drifted a little.",
    "All hands accounted for. The cook is still counting.",
    "Cannons polished, harpoons sharpened, snacks rationed.",
    "Sails patched where something with very large teeth tried them.",
    "The sky below the clouds goes on a long way. Best not to check how far.",
    "Somebody has been feeding the ship's cat Moon Berries again.",
    "Weather: fair. Odds of a sky whale: never zero.",
    "The helm sticks a little to port. Charming, really.",
];

/// Without the spaces, tabs and line ends round it.
pub(crate) fn trim(text: &[u8]) -> &[u8] {
    let blank = |c: &u8| matches!(c, b' ' | b'\t' | b'\r' | b'\n');
    let Some(first) = text.iter().position(|c| !blank(c)) else {
        return &[];
    };
    let last = text.iter().rposition(|c| !blank(c)).unwrap_or(first);
    &text[first..=last]
}
