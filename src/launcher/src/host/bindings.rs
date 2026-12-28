//! What the Controls deck calls the keys and the controller's buttons. The numbers are SDL's, which
//! `c/host_layer.cpp` checks.

use super::system::{self, pad};
use crate::controls::CONTROL_LABELS;

/// A key's name, as SDL has it but for a few.
pub fn key_name(scancode: i32) -> String {
    let own = match scancode {
        40 => "Enter",
        53 => "`",
        79 => "Right arrow",
        80 => "Left arrow",
        81 => "Down arrow",
        82 => "Up arrow",
        _ => {
            let name = system::key_name(scancode);
            return if name.is_empty() { format!("Key {scancode}") } else { name };
        }
    };
    own.into()
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Maker {
    PlayStation,
    Xbox,
    Nintendo,
    Other,
}

const PS3: i32 = 4;
const PS4: i32 = 5;
const PS5: i32 = 6;

fn maker(pad_type: i32) -> Maker {
    match pad_type {
        PS3..=PS5 => Maker::PlayStation,
        2 | 3 => Maker::Xbox,
        7 | 10 => Maker::Nintendo,
        _ => Maker::Other,
    }
}

/// Controller 1's button by what is printed on it where SDL knows (A, Cross), else where it is.
pub fn button_name(button: i32) -> String {
    name_of_button(button, pad::label(button), pad::kind())
}

fn name_of_button(button: i32, label: i32, pad_type: i32) -> String {
    const LABELS: [&str; 8] = ["A", "B", "X", "Y", "Cross", "Circle", "Square", "Triangle"];
    if let Some(name) = usize::try_from(label - 1).ok().and_then(|label| LABELS.get(label)) {
        return (*name).into();
    }
    // Start and Back by the names printed on the pad's own type.
    let maker = maker(pad_type);
    let name = match (button, maker) {
        (0, _) => "Bottom face button",
        (1, _) => "Right face button",
        (2, _) => "Left face button",
        (3, _) => "Top face button",
        (4, Maker::PlayStation) => match pad_type {
            PS3 => "Select",
            PS4 => "Share",
            _ => "Create",
        },
        (4, Maker::Xbox) => "View",
        (4, Maker::Nintendo) => "Minus",
        (4, Maker::Other) => "Back",
        (5, _) => "Home",
        (6, Maker::PlayStation) if pad_type != PS3 => "Options",
        (6, Maker::Xbox) => "Menu",
        (6, Maker::Nintendo) => "Plus",
        (6, _) => "Start",
        (7, _) => "Left stick click",
        (8, _) => "Right stick click",
        (9, _) => "Left shoulder",
        (10, _) => "Right shoulder",
        (11, _) => "D-pad up",
        (12, _) => "D-pad down",
        (13, _) => "D-pad left",
        (14, _) => "D-pad right",
        (15, Maker::PlayStation) => "Mute",
        (15, Maker::Xbox) => "Share",
        (15, Maker::Nintendo) => "Capture",
        (15, Maker::Other) => "Extra button",
        (20, _) => "Touchpad",
        _ => return format!("Button {button}"),
    };
    name.into()
}

/// Where a control that takes no button of the player's choosing stays.
pub fn fixed_name(control: usize) -> &'static str {
    match (CONTROL_LABELS[control].group, CONTROL_LABELS[control].name) {
        ("Buttons", "L") => "Left trigger",
        ("Buttons", "R") => "Right trigger",
        ("Stick", _) => "Left stick",
        ("C-stick", _) => "Right stick",
        _ => "",
    }
}
