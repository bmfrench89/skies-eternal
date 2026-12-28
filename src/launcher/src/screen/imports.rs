//! The imports' panels, each under its option's row.

use super::host::{DiscImport, Host, Import, Phase};
use super::look::{Look, BAD, CREAM, DIM, GOOD};
use crate::imgui::{at, rgb, rgba, Colour};

/// A running import's bar, with Cancel beside it.
fn import_bar(look: &Look, host: &mut dyn Host, what: Import, import: &DiscImport, width: f32, moon: Colour) {
    let (ui, u, body) = (look.ui, look.u, look.fonts.body);
    let cancel_w = ui.with_font(body, || ui.text_size("Cancel").x) + ui.frame_padding().x * 2.0;
    let bar_w = (width - cancel_w - u.px(12.0)).max(u.px(80.0));
    let bar_h = u.px(14.0);
    let mut p = ui.cursor();
    p.y += u.px(8.0);
    let list = look.list();
    let fraction = if import.total > 0 { (import.done as f32 / import.total as f32).min(1.0) } else { 0.0 };
    let filled = (bar_w * fraction).max(bar_h);
    list.fill_rect(p, at(p.x + bar_w, p.y + bar_h), rgb(40, 62, 100), bar_h * 0.5);
    if fraction > 0.0 {
        list.fill_rect(p, at(p.x + filled, p.y + bar_h), moon.fade(0.9), bar_h * 0.5);
    }
    // A glint running along the filled part, so the bar shows life between songs.
    let glint = (ui.time() * 0.6 % 1.0) as f32 * filled;
    list.fill_circle(at(p.x + glint, p.y + bar_h * 0.5), bar_h * 0.35, rgba(255, 255, 255, 0.35), 16);
    ui.dummy(at(bar_w, u.px(30.0)));
    look.beside(12.0);
    if ui.with_font(body, || look.button("Cancel", None)) {
        host.cancel_import(what);
    }
}

/// How a finished or failed import's message is coloured.
fn message_colour(phase: Phase) -> Colour {
    match phase {
        Phase::Done => GOOD,
        Phase::Failed => BAD,
        Phase::Idle | Phase::Running => DIM,
    }
}

/// How long a running music import has to go.
fn time_left(import: &DiscImport) -> String {
    if import.done < 2 || import.seconds <= 10.0 || import.done >= import.total {
        return "The first songs take longest. The launcher stays open while it works.".into();
    }
    let left = import.seconds / f64::from(import.done) * f64::from(import.total - import.done);
    if left < 60.0 {
        return "Under a minute to go.".into();
    }
    let minutes = (left / 60.0 + 0.5) as u32;
    format!("About {minutes} minute{} to go.", if minutes == 1 { "" } else { "s" })
}

/// A disc's file name, with its folder's where the name alone says little: a .gdi is often just
/// "disc.gdi".
fn disc_name(disc: &[u8]) -> &[u8] {
    let is_slash = |c: &u8| matches!(c, b'/' | b'\\');
    let Some(slash) = disc.iter().rposition(is_slash) else {
        return disc;
    };
    let name = &disc[slash + 1..];
    let says_arcadia = name.windows(7).any(|part| part == b"arcadia" || part == b"Arcadia");
    if name.len() > 4 && !says_arcadia && slash > 0 {
        let folder = disc[..slash].iter().rposition(is_slash).map_or(0, |up| up + 1);
        return &disc[folder..];
    }
    name
}

fn dreamcast_running(look: &Look, host: &mut dyn Host, what: Import, import: &DiscImport, width: f32, moon: Colour) {
    let textures = what == Import::Textures;
    let doing = if import.total == 0 {
        "Reading your Dreamcast discs...".into()
    } else if textures {
        format!("{}...", import.song)
    } else {
        format!("Recording the Dreamcast's music: {} of {} ({})", import.done, import.total, import.song)
    };
    look.text(CREAM, doing);
    import_bar(look, host, what, import, width, moon);
    look.text(DIM, if textures { "The launcher stays open while it works.".into() } else { time_left(import) });
}

/// A Dreamcast import, under its option's row: a button that makes the music or the textures from
/// the player's own Dreamcast discs, then a progress bar while it runs.
pub fn dreamcast_panel(look: &Look, host: &mut dyn Host, what: Import, width: f32, moon: Colour) {
    let textures = what == Import::Textures;
    let import = host.import_state(what);
    let (ui, small) = (look.ui, look.fonts.small);
    ui.with_id(if textures { "texture_import" } else { "music_import" }, || {
        look.gap(4.0);
        if import.phase == Phase::Running {
            ui.with_font(small, || dreamcast_running(look, host, what, &import, width, moon));
            return;
        }
        if !import.message.is_empty() {
            look.paragraph(small, message_colour(import.phase), width, &import.message);
        }
        if !import.available {
            let what = if textures { "textures" } else { "music" };
            let words =
                format!("This copy of the game has no importer beside it (dcaudio), so the {what} can't be made here.");
            look.paragraph(small, DIM, width, words);
            return;
        }
        if !import.discs.is_empty() {
            let names: Vec<&[u8]> = import.discs.iter().map(|disc| disc_name(disc)).collect();
            let words = [b"Found your Dreamcast discs: ", names.join(&b", "[..]).as_slice(), b"."].concat();
            look.paragraph(small, DIM, width, words);
        } else if !import.can_choose {
            look.paragraph(small, DIM, width, &import.hint);
        } else if textures {
            look.paragraph(
                small,
                DIM,
                width,
                "Make them from your own Skies of Arcadia Dreamcast discs (.chd, or .gdi with its tracks) and the \
                 GameCube disc you play from. The textures stay on this machine.",
            );
        } else {
            look.paragraph(
                small,
                DIM,
                width,
                "Make it from your own Skies of Arcadia Dreamcast discs (.chd, or .gdi with its tracks): the \
                 Dreamcast's sound driver plays every song once, on every core, and the recordings stay on this \
                 machine.",
            );
        }
        ui.with_font(look.fonts.body, || {
            let found = !import.discs.is_empty();
            if found {
                let label = match (import.phase, textures) {
                    (Phase::Done, _) => "Import again",
                    (_, true) => "Import the Dreamcast textures",
                    (_, false) => "Import the Dreamcast music",
                };
                if look.button(label, Some(moon)) {
                    host.start_import(what, false);
                }
            }
            if import.can_choose {
                if found {
                    look.beside(8.0);
                }
                let label = if found { "Other discs..." } else { "Import from my Dreamcast discs..." };
                if look.button(label, Some(moon)) {
                    host.start_import(what, true);
                }
            }
        });
    });
}

/// Importing the European or Japanese disc, under its row: offered while the row holds a disc
/// image, and gone once it holds the import, but for what it said.
pub fn second_disc_panel(look: &Look, host: &mut dyn Host, what: Import, width: f32, moon: Colour) {
    let import = host.import_state(what);
    let running = import.phase == Phase::Running;
    if !running && !import.available && import.message.is_empty() {
        return;
    }
    let small = look.fonts.small;
    look.ui.with_id("disc_import", || {
        look.gap(4.0);
        if running {
            let copying = import.done < 500;
            let doing =
                if copying { "Copying what the game uses..." } else { "Checking the copy against the disc..." };
            look.ui.with_font(small, || {
                look.ui.wrapped(width, || look.text(CREAM, doing));
                import_bar(look, host, what, &import, width, moon);
            });
            return;
        }
        if !import.message.is_empty() {
            look.paragraph(small, message_colour(import.phase), width, &import.message);
        }
        if !import.available {
            return;
        }
        let offer = if what == Import::European {
            "Short of space? The game uses only a small part of this disc. Import it once and the full image isn't \
             needed to play."
        } else {
            "Short of space? The game uses only the voices and text of this disc. Import it once and the full image \
             isn't needed to play."
        };
        look.paragraph(small, DIM, width, offer);
        let pressed =
            look.ui.with_font(look.fonts.body, || look.button("Import what the game needs", Some(moon)));
        if pressed {
            host.start_import(what, false);
        }
    });
}
