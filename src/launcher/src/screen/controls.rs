//! The Controls deck: the keyboard's layouts, every control's key and button, and the port's own
//! keys. On Android, the touch controls' editor opens from here too.

use super::host::{ControlsView, Host, Listening};
use super::look::{moon, Fonts, Look, Scale, CREAM, DIM, GOLD};
use super::Screen;
use crate::controls::{CONTROL_LABELS, LAYOUT_LABELS};
use crate::imgui::{TouchEditor, Ui};
use crate::options::Deck;

/// What the port reads that no GameCube button has.
const OWN_KEYS: [(&str, &str); 6] = [
    ("Tab", "Fast-forward while held (Gameplay: Fast-forward while held)"),
    ("Backtick (`)", "Battle speed on or off, in a battle (Gameplay: Battle speed)"),
    ("Backspace", "The dialogue log"),
    ("P", "Photo mode"),
    ("F12", "Save a screenshot"),
    ("F11", "Full screen or a window"),
];

/// The buttons that put a whole layout on the keys. True when one was pressed.
fn layouts(look: &Look, host: &mut dyn Host, view: &ControlsView) -> bool {
    let mut pressed = false;
    let moon = moon(Deck::Controls);
    look.ui.with_id("layouts", || {
        for (layout, label) in LAYOUT_LABELS.iter().enumerate() {
            if layout > 0 {
                look.beside(6.0);
            }
            let lit = view.layout == Some(layout);
            if look.ui.with_index(layout, || look.choice_button(label, lit, moon)) {
                host.use_layout(layout);
                pressed = true;
            }
        }
    });
    if view.layout.is_none() && !view.rows.is_empty() {
        look.beside(10.0);
        look.tag("your own", moon);
    }
    pressed
}

/// The table's columns, from the deck's left.
struct Columns {
    left: f32,
    what: f32,
    key: f32,
    pad: f32,
    key_width: f32,
    pad_width: f32,
    gap: f32,
}

impl Columns {
    fn new(look: &Look, width: f32) -> Columns {
        let u = look.u;
        let (names, gap) = (u.px(64.0), u.px(10.0));
        // The keys and the buttons get narrower where a small window has no room beside the names.
        let narrower = ((width - names - 2.0 * gap) / u.px(320.0)).min(1.0);
        let (key_width, pad_width) = (u.px(150.0) * narrower, u.px(170.0) * narrower);
        let pad = width - pad_width;
        Columns {
            left: look.ui.local_cursor().x,
            what: names + gap,
            key: pad - gap - key_width,
            pad,
            key_width,
            pad_width,
            gap,
        }
    }
}

/// A group's name over its rows, and over the first the columns' names.
fn group_heading(look: &Look, columns: &Columns, group: &str, first: bool) {
    let ui = look.ui;
    look.gap(if first { 0.0 } else { 6.0 });
    ui.set_local_cursor_x(columns.left);
    look.font_text(look.fonts.bold, GOLD, group);
    if first {
        ui.same_line_at(columns.left + columns.key);
        look.font_text(look.fonts.small, DIM, "Keyboard");
        ui.same_line_at(columns.left + columns.pad);
        look.font_text(look.fonts.small, DIM, "Controller");
    }
}

/// Every control: its name and what it does, its key, its controller button. True when a cell was
/// pressed.
fn table(look: &Look, host: &mut dyn Host, view: &ControlsView, width: f32, time: f64) -> bool {
    let ui = look.ui;
    let moon = moon(Deck::Controls);
    let columns = Columns::new(look, width);
    let what_width = columns.key - columns.gap - columns.what;
    let mut pressed = false;
    let mut group = "";
    for (row, (label, cells)) in CONTROL_LABELS.iter().zip(&view.rows).enumerate() {
        ui.with_index(row, || {
            if label.group != group {
                group = label.group;
                group_heading(look, &columns, group, row == 0);
            }
            ui.set_local_cursor_x(columns.left);
            ui.align_text_to_frame();
            look.text(CREAM, label.name);
            if what_width >= look.u.px(90.0) && !label.what.is_empty() {
                ui.same_line_at(columns.left + columns.what);
                look.text(DIM, look.shorten(label.what.as_bytes(), what_width));
            }
            let mut cell = |id, name: &str, button, ask, cell_width| {
                let cell = Listening { row, button };
                let listening = view.listening == Some(cell);
                if look.binding_cell(id, name, listening.then_some(ask), cell_width, time, moon) {
                    pressed = true;
                    if listening {
                        host.stop_listening();
                    } else {
                        host.listen(cell);
                    }
                }
            };
            ui.same_line_at(columns.left + columns.key);
            cell("key", &cells.key, false, "Press a key", columns.key_width);
            ui.same_line_at(columns.left + columns.pad);
            if cells.button_settable {
                cell("pad", &cells.button, true, "Press a button", columns.pad_width);
            } else {
                ui.align_text_to_frame();
                look.text(DIM, look.shorten(cells.button.as_bytes(), columns.pad_width));
            }
        });
    }
    pressed
}

fn controller(look: &Look, host: &mut dyn Host, view: &ControlsView, width: f32) {
    let body = look.fonts.body;
    look.heading("Controller");
    if view.controller.is_empty() {
        look.paragraph(
            body,
            DIM,
            width,
            "No controller connected. Plug one in to change its buttons here; the game takes it as a GameCube pad, by \
             position, until you do.",
        );
        return;
    }
    let words = format!(
        "Controller 1 is {}. Its buttons are matched to the GameCube pad's by position; the sticks and triggers stay \
         where they are.",
        view.controller
    );
    look.paragraph(body, DIM, width, words);
    look.gap(2.0);
    if look.ui.with_font(body, || look.button("Put its buttons back", None)) {
        host.reset_controller();
    }
}

fn own_keys(look: &Look, width: f32) {
    let (ui, u) = (look.ui, look.u);
    let left = ui.local_cursor().x;
    look.heading("The port's own keys");
    ui.with_font(look.fonts.body, || {
        for (key, what) in OWN_KEYS {
            ui.set_local_cursor_x(left);
            look.text(CREAM, key);
            ui.same_line_at(left + u.px(130.0));
            ui.wrapped(width - u.px(130.0), || look.text(DIM, what));
        }
    });
    look.paragraph(
        look.fonts.small,
        DIM,
        width,
        "Tab, the backtick, Backspace and P step aside for a GameCube button you put on them above. On a controller, \
         the left shoulder fast-forwards, the right stick's click switches battle speed and Back opens the log, unless \
         you put a GameCube button there.",
    );
}

pub fn controls_section(look: &Look, host: &mut dyn Host, width: f32, time: f64) {
    let view = host.controls();
    let body = look.fonts.body;
    look.heading("Keyboard layout");
    look.paragraph(
        body,
        DIM,
        width,
        "Dolphin's is the emulator's own (arrows move, X and Z confirm and cancel). WASD puts the left hand on W, A, S \
         and D, Space confirms and Escape cancels. Start from either and change any key below; it all saves as you go.",
    );
    look.gap(2.0);
    let layout_pressed = look.ui.with_font(body, || layouts(look, host, &view));
    look.gap(8.0);
    let cell_pressed = look.ui.with_font(body, || table(look, host, &view, width, time));
    // A click anywhere else stops a row listening.
    if view.listening.is_some() && !layout_pressed && !cell_pressed && look.ui.left_clicked() {
        host.stop_listening();
    }
    look.gap(12.0);
    controller(look, host, &view, width);
    look.gap(12.0);
    own_keys(look, width);
}

/// Under the touch controls' options on Android: the button that opens the editor.
pub fn touch_section(look: &Look, screen: &mut Screen, width: f32) {
    look.heading("Arrange the touch controls");
    look.paragraph(
        look.fonts.body,
        DIM,
        width,
        "Drag each button, the D-pad and the sticks where your thumbs want them, make any of them bigger or smaller, \
         or hide one you never use. Each face-button style keeps its own arrangement.",
    );
    look.gap(4.0);
    if look.small_button("Arrange...") {
        let style = look.launcher.get(&screen.settings, "touch_style");
        screen.touch_editor = Some(TouchEditor::open(&screen.touch_layout_path, style));
    }
    look.gap(14.0);
}

/// The editor over the whole window, until its Done.
pub fn edit_touch_controls(ui: &Ui, screen: &mut Screen, chosen_size: &[u8], fonts: Fonts, scale: Scale) {
    let Some(editor) = &mut screen.touch_editor else {
        return;
    };
    let size = match chosen_size {
        b"small" => 0.85,
        b"large" => 1.15,
        _ => 1.0,
    };
    if editor.draw(ui, size, fonts.bold, fonts.body, scale.factor()) {
        if editor.changed() && !screen.touch_layout_path.is_empty() {
            editor.save(&screen.touch_layout_path);
        }
        screen.touch_editor = None;
    }
}
