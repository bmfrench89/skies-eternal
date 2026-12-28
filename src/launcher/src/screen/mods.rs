//! The Mods deck's list, and the folders for people who make them.

use super::host::Host;
use super::look::{Look, CREAM, DIM};
use super::Screen;
use crate::imgui::at;
use crate::mods::Mod;
use crate::rules::locked;

/// Who made it, and a button to the original's page (mod.txt's `author:` and `link:`, which the
/// bundled mods carry as their credit).
fn credit(look: &Look, host: &mut dyn Host, wanted: &Mod) {
    if !wanted.author.is_empty() {
        look.ui.align_text_to_frame();
        look.text(DIM, [b"by ", wanted.author.as_slice()].concat());
        if !wanted.link.is_empty() {
            look.beside(8.0);
        }
    }
    if !wanted.link.is_empty() {
        if look.ui.small_button("Original page") {
            host.open_url(&wanted.link);
        }
        if look.ui.item_hovered() {
            look.ui.set_tooltip(&wanted.link);
        }
    }
}

fn mod_list(look: &Look, screen: &mut Screen, host: &mut dyn Host, width: f32) {
    let ui = look.ui;
    let count = screen.mods.len();
    for i in 0..count {
        ui.with_index(i, || {
            if look.switch("##mod", screen.mods[i].enabled) {
                screen.mods[i].enabled = !screen.mods[i].enabled;
                screen.mods_changed = true;
            }
            look.beside(12.0);
            let text_x = ui.local_cursor().x;
            ui.align_text_to_frame();
            let this = &screen.mods[i];
            look.text(
                if this.enabled { CREAM } else { DIM },
                if this.title.is_empty() { &this.name } else { &this.title },
            );
            let below = ui.local_cursor().y;
            ui.same_line_at(width - look.u.px(74.0));
            if ui.disabled_if(i == 0, || ui.up_button("##up")) {
                screen.mods.swap(i, i - 1);
                screen.mods_changed = true;
            }
            look.beside(6.0);
            if ui.disabled_if(i + 1 == count, || ui.down_button("##down")) {
                screen.mods.swap(i, i + 1);
                screen.mods_changed = true;
            }
            let this = &screen.mods[i];
            if !this.author.is_empty() || !this.link.is_empty() {
                ui.set_local_cursor(at(text_x, below));
                credit(look, host, this);
            }
        });
    }
}

pub fn mods_section(look: &Look, screen: &mut Screen, host: &mut dyn Host, width: f32) {
    let (ui, u) = (look.ui, look.u);
    look.heading("Installed mods");
    let scripts_on = match look.launcher.find("scripts") {
        Some(scripts) if !locked(scripts, &screen.base) => look.launcher.get(&screen.settings, "scripts") == b"on",
        _ => !screen.base.has("--no-scripts"),
    };
    let body = look.fonts.body;
    if !scripts_on {
        look.paragraph(body, DIM, ui.available().x, "Enemy scripts are off, so the mods stay ashore.");
    } else if screen.mods.is_empty() {
        look.paragraph(
            body,
            DIM,
            width,
            "No mods yet. A mod is a folder inside the mods folder; the game fills the scripts folder from your disc \
             the first time it sails.",
        );
    } else {
        ui.with_font(body, || mod_list(look, screen, host, width));
    }
    look.gap(4.0);
    let folder = [screen.scripts_folder.as_slice(), b"/mods"].concat();
    ui.with_font(body, || {
        if look.button("Open the mods folder", None) {
            host.open_folder(&folder);
        }
        look.beside(12.0);
        ui.align_text_to_frame();
        ui.with_font(look.fonts.small, || look.text(DIM, look.shorten(&folder, width - u.px(150.0))));
    });
    look.gap(14.0);
}

/// Over the rows that follow the list.
pub fn makers_heading(look: &Look, width: f32) {
    look.heading("For mod makers");
    look.paragraph(look.fonts.body, DIM, width, "For making mods: folders that stand in for parts of the disc.");
    look.gap(8.0);
}
