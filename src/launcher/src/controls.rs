//! What the Controls section says of each GameCube control, in the order of `SKIES_CONTROL_*`
//! (src/features/controls/controls.h).

pub struct ControlLabel {
    /// "A", "Up".
    pub name: &'static str,
    /// "Buttons", "Stick", "D-pad", "C-stick".
    pub group: &'static str,
    /// What it does in the game, or "" where that is not known for sure.
    pub what: &'static str,
}

const fn label(name: &'static str, group: &'static str, what: &'static str) -> ControlLabel {
    ControlLabel { name, group, what }
}

/// What each does is from the decomp where it is given: X opens the field menu
/// (`field_menu_opener_task`), Start shows or hides the minimap on foot
/// (`minimap_toggle_on_start`), L and R and the C-stick turn the camera (docs/camera-control.md),
/// L + R + Z saves anywhere (docs/saves.md).
pub const CONTROL_LABELS: [ControlLabel; 20] = [
    label("A", "Buttons", "Confirm, talk"),
    label("B", "Buttons", "Cancel"),
    label("X", "Buttons", "Open the menu"),
    label("Y", "Buttons", ""),
    label("Z", "Buttons", "With L and R: save anywhere"),
    label("Start", "Buttons", "Minimap on foot"),
    label("L", "Buttons", "Turn the camera"),
    label("R", "Buttons", "Turn the camera"),
    label("Up", "Stick", "Move"),
    label("Down", "Stick", "Move"),
    label("Left", "Stick", "Move"),
    label("Right", "Stick", "Move"),
    label("Up", "D-pad", ""),
    label("Down", "D-pad", ""),
    label("Left", "D-pad", ""),
    label("Right", "D-pad", ""),
    label("Up", "C-stick", ""),
    label("Down", "C-stick", ""),
    label("Left", "C-stick", "Turn the camera"),
    label("Right", "C-stick", "Turn the camera"),
];

/// The keyboard layouts' names on their buttons (`SKIES_LAYOUT_*`).
pub const LAYOUT_LABELS: [&str; 2] = ["Dolphin's", "WASD"];
