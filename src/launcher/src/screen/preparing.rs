//! The screen after Set Sail while the game makes the disc's scripts ready: the same sky, and a
//! panel that says what it is waiting for.

use super::look::{Scale, CREAM, DIM, GOLD, PANEL};
use super::{sky, Fonts};
use crate::imgui::{at, rgba, Font, Ui};

const LINES: [&str; 2] =
    ["The crew is copying the scripts off your disc.", "It happens once, and again after some updates."];

/// One frame, `time` seconds in, with `done` (0 to 1) of the work behind it.
pub fn draw_preparing(ui: &Ui, fonts: Fonts, u: Scale, time: f64, done: f32, night: bool) {
    let size = ui.display_size();
    let list = ui.background_list();
    let dark = if night { 1.0 } else { 0.0 };
    sky::draw_sky(list, u, size, time, 0.0, dark);
    sky::draw_ship(list, u, size, time, None, dark);

    let (width, height) = (u.px(480.0).min(size.x - u.px(24.0)), u.px(176.0));
    let a = at((size.x - width) * 0.5, (size.y - height) * 0.5);
    let b = at(a.x + width, a.y + height);
    list.fill_rect(a, b, PANEL, u.px(14.0));
    list.rect(a, b, GOLD.fade(0.7), u.px(14.0), u.px(1.5));

    let centred = |font: Font, y: f32, colour, words: &str| {
        let x = (size.x - ui.font_text_size(font, words).x) * 0.5;
        list.font_text(font, at(x, a.y + u.px(y)), colour, words);
    };
    centred(fonts.heading, 18.0, GOLD, "Making ready to sail");
    centred(fonts.body, 62.0, CREAM, LINES[0]);
    centred(fonts.body, 88.0, DIM, LINES[1]);

    let (left, right) = (a.x + u.px(28.0), b.x - u.px(28.0));
    let (top, bottom) = (b.y - u.px(42.0), b.y - u.px(28.0));
    let round = u.px(7.0);
    list.fill_rect(at(left, top), at(right, bottom), rgba(255, 255, 255, 0.12), round);
    let filled = (right - left) * done.clamp(0.0, 1.0);
    if filled > round * 2.0 {
        list.fill_rect(at(left, top), at(left + filled, bottom), GOLD, round);
    }

    // Out of the white (by night, the dark) that the ship left into.
    let haze = 1.0 - (time / 0.5) as f32;
    if haze > 0.0 {
        let end = rgba(255, 255, 255, haze).mix(rgba(8, 14, 34, haze), dark);
        ui.foreground_list().fill_rect(at(0.0, 0.0), size, end, 0.0);
    }
}
