//! The What's new deck: where new versions are announced, and this version's notes.

use super::host::Host;
use super::look::{Look, CREAM, DIM, GOLD};
use super::Screen;
use super::{DISCORD_URL, WEBSITE_URL};
use crate::imgui::{at, rgb, Part, Point};
use crate::notes::{is_release, parse_notes, parse_version, Block, BlockKind};

/// The top of the deck. The launcher never goes online itself (Endymion, 2026-12-13), so these
/// open the website and the Discord in the browser.
pub fn links(look: &Look, host: &mut dyn Host, width: f32) {
    let body = look.fonts.body;
    look.paragraph(
        body,
        DIM,
        width,
        "New versions are announced on the website and the Discord, with their downloads. The launcher never goes \
         online by itself.",
    );
    look.gap(2.0);
    let gold = [
        (Part::Button, rgb(226, 152, 42)),
        (Part::ButtonHovered, rgb(255, 190, 80)),
        (Part::ButtonActive, rgb(255, 214, 120)),
        (Part::Border, rgb(255, 244, 200)),
        (Part::Text, rgb(60, 30, 4)),
    ];
    if look.painted_button("skieseternal.com", 34.0, &gold) {
        host.open_url(WEBSITE_URL.as_bytes());
    }
    look.small_tooltip(&format!("Opens {WEBSITE_URL} in your browser."));
    look.beside(12.0);
    if look.discord_button("Discord", 34.0) {
        host.open_url(DISCORD_URL.as_bytes());
    }
    look.small_tooltip(&format!("Opens {DISCORD_URL} in your browser."));
    look.gap(10.0);
    look.rule(width, 10.0);
}

/// How far a press of Up or Down scrolls the notes: two lines or so.
const STEP: f32 = 48.0;

fn bullet(look: &Look, block: &Block, width: f32) {
    let (ui, u) = (look.ui, look.u);
    ui.with_font(look.fonts.body, || {
        let indent = u.px(20.0 + 18.0 * block.indent as f32);
        let p = ui.cursor();
        let c = at(p.x + indent - u.px(11.0), p.y + ui.line_height() * 0.55);
        let r = u.px(3.5);
        let diamond: [Point; 4] = [at(c.x, c.y - r), at(c.x + r, c.y), at(c.x, c.y + r), at(c.x - r, c.y)];
        look.list().fill_convex(&diamond, if block.indent > 0 { GOLD.fade(0.6) } else { GOLD });
        ui.wrapped(width, || {
            ui.set_local_cursor_x(ui.local_cursor().x + indent);
            ui.text(&block.text);
        });
    });
    look.gap(1.0);
}

/// Release notes, drawn from their Markdown, from the first version's heading on (CHANGELOG.md's
/// own introduction is left out).
fn notes(look: &Look, markdown: &str, width: f32) {
    let mut last = BlockKind::Gap;
    for block in parse_notes(markdown).iter().skip_while(|block| block.kind != BlockKind::Heading) {
        let under_heading = matches!(last, BlockKind::Heading | BlockKind::Subheading);
        last = block.kind;
        match block.kind {
            BlockKind::Heading => {
                look.gap(4.0);
                look.paragraph(look.fonts.bold, GOLD, width, &block.text);
                look.gap(2.0);
            }
            BlockKind::Subheading => look.paragraph(look.fonts.bold, CREAM, width, &block.text),
            BlockKind::Bullet => bullet(look, block, width),
            BlockKind::Paragraph => look.paragraph(look.fonts.body, DIM, width, &block.text),
            // A heading keeps its lines close: no blank line's gap under it.
            BlockKind::Gap if under_heading => {}
            BlockKind::Gap => look.gap(6.0),
        }
    }
}

/// The notes have nothing to press, so the arrows and the D-pad would step over them to Set Sail. They have a place
/// for the focus: on it, Up and Down scroll, and at either end the next press moves on. Held down, it stays at the end.
fn read_with_keys(look: &Look, screen: &mut Screen, width: f32) {
    let (ui, u) = (look.ui, look.u);
    let start = ui.cursor();
    let (view, bottom) = (ui.window_top(), ui.window_top() + ui.window_height());
    let top = start.y.max(view);
    // The middle third of the notes in sight, not all of them: when a controller's move begins, ImGui drops a focus
    // that reaches out of the window.
    let third = ((bottom - top) / 3.0).max(u.px(8.0));
    ui.set_cursor(at(start.x, top + third));
    super::own_ring(ui, || ui.invisible_button("##notes", at(width, third)));
    look.mark("notes", "");
    let reading = ui.item_focused() && ui.nav_visible();
    ui.set_cursor(start);
    if !reading {
        screen.reading_to = None;
        return;
    }
    let ring = at(start.x - u.px(6.0), top + u.px(2.0));
    look.list().rect(ring, at(start.x + width + u.px(4.0), bottom - u.px(2.0)), GOLD.fade(0.6), u.px(8.0), u.px(1.5));

    let (now, end) = (ui.scroll(), ui.scroll_end());
    let from = screen.reading_to.unwrap_or(now);
    let step = match (ui.up_pressed(), ui.down_pressed()) {
        (true, false) => -u.px(STEP),
        (false, true) => u.px(STEP),
        _ => 0.0,
    };
    let to = (from + step).clamp(0.0, end);
    let scrolls = (to - from).abs() >= 1.0;
    if scrolls {
        screen.reading_to = Some(to);
    }
    // ImGui repeats a held key for the focus at a rate of its own, so on frames with no step too.
    if scrolls || !ui.first_press() {
        ui.keep_focus();
    }
    if let Some(to) = screen.reading_to {
        // Most of the way in a tenth of a second.
        let next = now + (to - now) * (1.0 - (-25.0 * ui.delta_time()).exp());
        let there = (to - next).abs() < 1.0;
        ui.scroll_to(if there { to } else { next });
        if there {
            screen.reading_to = None;
        }
    }
}

/// The bottom of the deck: this version's notes and the ones before (CHANGELOG.md).
pub fn changelog(look: &Look, screen: &mut Screen, width: f32) {
    read_with_keys(look, screen, width);
    look.heading("In this version");
    let version = screen.version.as_str();
    let build = if version.is_empty() { "unknown" } else { version };
    let after = if version.is_empty() || is_release(version) {
        ""
    } else if parse_version(version).is_some() {
        " (a build after that release: its notes may run ahead)"
    } else {
        " (a build between releases)"
    };
    look.font_text(look.fonts.small, DIM, format!("This build: {build}{after}"));
    if screen.whats_new.is_empty() {
        look.paragraph(look.fonts.body, DIM, width, "No notes came with this build.");
    } else {
        notes(look, &screen.whats_new, width);
    }
}
