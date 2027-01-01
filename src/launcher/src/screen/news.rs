//! The What's new deck: where new versions are announced, and this version's notes.

use super::host::Host;
use super::look::{Look, CREAM, DIM, GOLD};
use super::Screen;
use super::{DISCORD_URL, WEBSITE_URL};
#[cfg(feature = "new-version")]
use super::RELEASES_URL;
use crate::imgui::{at, rgb, Colour, Part, Point};
#[cfg(feature = "new-version")]
use crate::notes::Version;
use crate::notes::{is_release, parse_notes, parse_version, Block, BlockKind};
#[cfg(feature = "new-version")]
use crate::options::NEW_VERSIONS;
use crate::rules::Launcher;

/// The newest version, when it is newer than this one and the player wants to know.
#[cfg(feature = "new-version")]
pub fn newer_version(launcher: &Launcher, screen: &Screen) -> Option<Version> {
    screen.newer.filter(|_| launcher.get(&screen.settings, NEW_VERSIONS) == b"on")
}

/// What the lookout calls down about it, under the panel.
#[cfg(feature = "new-version")]
pub fn newer_line(launcher: &Launcher, screen: &Screen) -> Option<String> {
    newer_version(launcher, screen).map(|newer| format!("Skies Eternal {newer} is out: see What's new."))
}
#[cfg(not(feature = "new-version"))]
pub fn newer_line(_: &Launcher, _: &Screen) -> Option<String> {
    None
}

/// "New" on the deck's row, its right edge's middle at `end`.
#[cfg(feature = "new-version")]
pub fn badge(look: &Look, end: Point) {
    let (list, u, small) = (look.list(), look.u, look.fonts.small);
    let words = look.ui.font_text_size(small, "New");
    let a = at(end.x - words.x - u.px(16.0), end.y - words.y * 0.5 - u.px(3.0));
    let b = at(end.x, end.y + words.y * 0.5 + u.px(3.0));
    list.fill_rect(a, b, GOLD.fade(0.85), u.px(10.0));
    list.font_text(small, at(a.x + u.px(8.0), a.y + u.px(3.0)), rgb(60, 30, 4), "New");
}

/// The notice that a newer version is out, at the top of the deck.
#[cfg(feature = "new-version")]
pub fn newer(look: &Look, screen: &Screen, host: &mut dyn Host, width: f32) {
    let Some(newer) = newer_version(look.launcher, screen) else {
        return;
    };
    let (ui, u) = (look.ui, look.u);
    let inset = u.px(16.0);
    let corner = ui.cursor();
    let inside = |draw: &mut dyn FnMut()| {
        ui.set_local_cursor_x(ui.local_cursor().x + inset);
        draw();
    };
    look.gap(6.0);
    inside(&mut || look.font_text(look.fonts.heading, GOLD, format!("Skies Eternal {newer} is out")));
    inside(&mut || look.font_text(look.fonts.small, DIM, format!("You have {}.", screen.version.trim_start_matches('v'))));
    look.gap(2.0);
    inside(&mut || {
        if look.painted_button("Open the release page", 34.0, &GOLD_BUTTON) {
            host.open_url(RELEASES_URL.as_bytes());
        }
        look.mark("new-version", "");
        look.small_tooltip(&format!("Opens {RELEASES_URL} in your browser."));
    });
    inside(&mut || {
        let words = "Download it there. The launcher never downloads or installs anything.";
        look.paragraph(look.fonts.small, DIM, width - 2.0 * inset, words);
    });
    look.gap(4.0);
    look.list().rect(corner, at(corner.x + width, ui.cursor().y), GOLD.fade(0.8), u.px(10.0), u.px(1.5));
    look.gap(10.0);
}

const GOLD_BUTTON: [(Part, Colour); 5] = [
    (Part::Button, rgb(226, 152, 42)),
    (Part::ButtonHovered, rgb(255, 190, 80)),
    (Part::ButtonActive, rgb(255, 214, 120)),
    (Part::Border, rgb(255, 244, 200)),
    (Part::Text, rgb(60, 30, 4)),
];

/// The website and the Discord, which open in the browser.
pub fn links(look: &Look, host: &mut dyn Host, width: f32) {
    let body = look.fonts.body;
    look.paragraph(
        body,
        DIM,
        width,
        if look.launcher.config.android {
            "New versions are announced on the website and the Discord, with their downloads. The launcher never \
             goes online by itself."
        } else {
            "New versions are announced on the website and the Discord, with their downloads."
        },
    );
    look.gap(2.0);
    if look.painted_button("skieseternal.com", 34.0, &GOLD_BUTTON) {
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
    if look.launcher.config.android {
        crash_log(look, host, width);
    }
}

/// The log, which Android keeps where a player's file manager can't reach (docs/android.md).
fn crash_log(look: &Look, host: &mut dyn Host, width: f32) {
    look.heading("If the game crashed");
    look.paragraph(
        look.fonts.body,
        DIM,
        width,
        "Share the log on the Discord, and we can see what went wrong. The game leaves your folders out of \
         its own lines, but a message from Android or a library could still name one. Nothing is sent until you pick \
         an app.",
    );
    look.gap(2.0);
    if look.small_button("Share the log") {
        host.share_log();
    }
    look.mark("share-log", "");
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
