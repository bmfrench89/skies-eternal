//! The cutscene viewer's scenes (docs/cutscene-viewer.md), from src/features/scenes/scene_list.c.

use std::ffi::{c_char, c_int, c_uint, CStr};
use std::path::Path;

/// src/features/scenes/scenes.h's `SkiesScene`.
#[repr(C)]
struct RawScene {
    id: *const c_char,
    title: *const c_char,
    about: *const c_char,
    script: *const c_char,
    left: c_int,
    seen: c_int,
    set: c_int,
    party: c_int,
    ends: c_int,
    more: c_int,
}

extern "C" {
    fn skies_scene_count() -> c_int;
    fn skies_scene_at(index: c_int) -> *const RawScene;
    fn skies_scene_flag_in_save(file: *const u8, length: c_uint, flag: c_int) -> c_int;
}

#[derive(Clone, Debug)]
pub struct Scene {
    /// What `--scene` takes.
    pub id: &'static str,
    pub title: &'static str,
    pub about: &'static str,
    /// The event flag its script sets as it starts.
    seen: c_int,
    /// Some save on the card has seen it.
    pub reached: bool,
}

/// Every scene, in the story's order, none of them reached.
pub fn all() -> Vec<Scene> {
    // SAFETY: the list and its strings are constants of the C side's.
    unsafe {
        let words = |string| CStr::from_ptr(string).to_str().unwrap_or_default();
        (0..skies_scene_count())
            .filter_map(|index| skies_scene_at(index).as_ref())
            .map(|raw| Scene {
                id: words(raw.id),
                title: words(raw.title),
                about: words(raw.about),
                seen: raw.seen,
                reached: false,
            })
            .collect()
    }
}

/// A .gci is this much about the save, then the save.
const GCI_HEADER: usize = 0x40;

/// Marks the scenes that some save in the card's folder has seen.
pub fn mark_reached(scenes: &mut [Scene], card: &Path) {
    let Ok(files) = std::fs::read_dir(card) else {
        return; // no card yet
    };
    for path in files.flatten().map(|file| file.path()) {
        if path.extension().is_none_or(|extension| extension != "gci") {
            continue;
        }
        let file = std::fs::read(&path).unwrap_or_default();
        let Some(save) = file.get(GCI_HEADER..) else {
            continue;
        };
        for scene in scenes.iter_mut() {
            // SAFETY: `save` is there for the call, and the length is its own.
            scene.reached |= unsafe { skies_scene_flag_in_save(save.as_ptr(), save.len() as c_uint, scene.seen) } != 0;
        }
    }
}
