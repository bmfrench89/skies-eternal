//! An option's row: its name, what it does, and its switch, choices or file.

use super::host::{Host, Import};
use super::imports;
use super::look::{moon, Look, AMBER, BAD, CREAM, DIM, GOLD, GOOD};
use super::Screen;
use crate::imgui::{at, rgb};
use crate::options::{Choice, Kind, Opt, DEMANDING};
use crate::rules::{locked, Launcher};
use crate::settings::BaseArgs;

/// What the command line says, for an option it decides.
fn command_line_says(option: &Opt, base: &BaseArgs) -> String {
    let Some(owner) = option.owners.iter().find(|owner| base.has(owner)) else {
        return String::new();
    };
    match base.value(owner) {
        value if value.is_empty() || value.starts_with(b"--") => (*owner).into(),
        value => format!("{owner} {}", String::from_utf8_lossy(value)),
    }
}

/// The choice the command line's flags make, if it is one the option has. A choice that is one
/// flag and its value ("--fast-forward 4") lights only when the command line gives the flag that
/// value; only then the first whose flag is there at all, since that alone would light the first
/// choice naming the flag (2x) whatever the value. A flag no choice stands for, such as
/// --sparring-from, lights none.
fn command_line_choice<'a>(option: &'a Opt, base: &BaseArgs) -> Option<&'a Choice> {
    let by_value = |choice: &&Choice| match choice.args.split_once(' ') {
        Some((flag, value)) => {
            !value.starts_with("--") && !value.contains(' ') && base.has(flag) && base.value(flag) == value.as_bytes()
        }
        None => false,
    };
    let by_flag = |choice: &&Choice| {
        let flag = choice.args.split(' ').next().unwrap_or_default().as_bytes();
        !flag.is_empty() && base.args.iter().any(|arg| arg == flag)
    };
    // An Off choice that writes no flag ("--auto-dialogue off" says what leaving it out does).
    let by_off = |choice: &&Choice| {
        choice.value == "off" && choice.args.is_empty() && option.owners.iter().any(|owner| base.value(owner) == b"off")
    };
    let choices = || option.choices.iter();
    choices().find(by_value).or_else(|| choices().find(by_off)).or_else(|| choices().find(by_flag))
}

/// The value a row shows: the saved one as it counts, or what the command line's flags say.
pub(super) fn shown_value<'a>(launcher: &Launcher, screen: &'a Screen, option: &'a Opt) -> &'a [u8] {
    let base = &screen.base;
    if !locked(option, base) {
        return launcher.effective(option, &screen.settings, base);
    }
    match option.kind {
        Kind::Toggle if option.flag.is_some_and(|flag| base.has(flag)) => b"on",
        Kind::Toggle => b"off",
        Kind::Choice => command_line_choice(option, base).map_or(&[], |choice| choice.value.as_bytes()),
        Kind::File | Kind::Folder => {
            option.owners.iter().find(|owner| base.has(owner)).map_or(&[], |owner| base.value(owner))
        }
    }
}

/// What greys the option, or some of its choices, by name.
fn greyed_by(launcher: &Launcher, screen: &Screen, option: &Opt) -> Option<String> {
    let (settings, base) = (&screen.settings, &screen.base);
    if let Some(other) = launcher.blocker(option, settings, base) {
        return Some(format!("off while {} is on", other.label));
    }
    let blocked: Vec<(&str, &Opt)> = option
        .choices
        .iter()
        .filter_map(|choice| Some((choice.label, launcher.choice_blocker(option, choice, settings, base)?)))
        .collect();
    let (_, other) = blocked.last()?;
    let names: Vec<&str> = blocked.iter().map(|(label, _)| *label).collect();
    Some(format!("{} off while {} is on", names.join(" and "), other.label))
}

/// The option's name, its tags and what it does.
fn row_text(look: &Look, screen: &Screen, host: &mut dyn Host, option: &Opt, width: f32) {
    let tag = |words: &str, colour| {
        look.beside(10.0);
        look.tag(words, colour);
    };
    look.font_text(look.fonts.bold, CREAM, option.label);
    if option.beta {
        tag("beta", rgb(140, 210, 255));
    }
    if option.prototype {
        tag("prototype", rgb(206, 160, 255));
    }
    if option.demanding {
        tag("demanding", rgb(255, 150, 90));
    }
    if screen.in_game && host.waits_for_start(option) {
        tag("from the game's next start", GOLD);
    } else if screen.in_game && option.id == "dreamcast_music" {
        tag("from the next song", GOLD); // the one playing ends as it began (dc_music.c)
    }
    if locked(option, &screen.base) {
        tag(&format!("set on the command line: {}", command_line_says(option, &screen.base)), AMBER);
    }
    if let Some(advice) = look.launcher.advice(option, &screen.settings, &screen.base) {
        tag(advice.text, if advice.warning { rgb(255, 128, 102) } else { GOLD });
    }
    if let Some(words) = greyed_by(look.launcher, screen, option) {
        tag(&words, AMBER);
    }
    look.paragraph(look.fonts.body, DIM, width, option.help);
    if look.launcher.strains(option, &screen.settings, &screen.base) {
        look.paragraph(look.fonts.body, AMBER, width, DEMANDING);
    }
}

/// A switch at the right of the row that starts at `top`, for the setting `name`. True when it is pressed.
fn row_switch(look: &Look, id: &str, name: &str, on: bool, width: f32, top: f32) -> bool {
    let (ui, u) = (look.ui, look.u);
    let below = ui.local_cursor();
    ui.set_local_cursor(at(below.x + width - u.px(56.0), top + u.px(4.0)));
    let pressed = look.switch(id, on);
    look.mark("set", name);
    ui.set_local_cursor_y(below.y.max(ui.local_cursor().y));
    pressed
}

/// A file's or a folder's row: the button that chooses it, its path, and how it stands.
fn path_row(look: &Look, screen: &mut Screen, host: &mut dyn Host, option: &Opt, width: f32) {
    let (ui, u, small) = (look.ui, look.u, look.fonts.small);
    let moon = moon(option.deck);
    let top = ui.local_cursor().y;
    // The disc is never optional. The font is: without one the game uses its built-in stand-in.
    let always = option.id == "disc";
    row_text(look, screen, host, option, if always { width } else { width - u.px(80.0) });
    let path = shown_value(look.launcher, screen, option).to_vec();
    if !always {
        let switch = format!("{}.use", option.id);
        let used = !path.is_empty() && look.launcher.get(&screen.settings, &switch) != b"off";
        if ui.disabled_if(path.is_empty(), || row_switch(look, "##use", &switch, used, width, top)) {
            screen.settings.set(&switch, if used { "off" } else { "on" });
        }
    }
    look.gap(2.0);
    // What to use is chosen in the launcher: the game's page only turns it on and off.
    if screen.in_game && path.is_empty() {
        look.paragraph(look.fonts.body, DIM, width, "None yet: choose it in the launcher.");
        return;
    }
    ui.with_font(look.fonts.body, || {
        if screen.in_game {
            let shown = host.shown_path(&path);
            look.text(CREAM, look.shorten(&shown, width - u.px(8.0)));
            return;
        }
        let label = if option.kind == Kind::Folder { "Choose folder..." } else { "Choose file..." };
        if look.button(label, Some(moon)) {
            host.pick(option);
        }
        look.beside(12.0);
        let left = width - ui.local_cursor().x + ui.content_left();
        ui.align_text_to_frame();
        if !path.is_empty() {
            let shown = host.shown_path(&path);
            look.text(CREAM, look.shorten(&shown, (left - u.px(8.0)).max(u.px(80.0))));
        } else if always {
            look.text(BAD, "Not chosen yet");
        } else {
            look.text(DIM, if option.id == "font" { "Built in" } else { "None" });
        }
    });
    if let Some(status) = host.status(option, &screen.settings) {
        look.paragraph(small, if status.good { GOOD } else { BAD }, width, status.text);
    }
    if screen.in_game {
        return;
    }
    if let Some(hint) = host.hint(option, &screen.settings) {
        look.paragraph(small, DIM, width, hint);
    }
    match option.id {
        "dreamcast_music" => imports::dreamcast_panel(look, host, Import::Music, width, moon),
        "dreamcast_textures" => imports::dreamcast_panel(look, host, Import::Textures, width, moon),
        "eu_disc" => imports::second_disc_panel(look, host, Import::European, width, moon),
        "jp_disc" => imports::second_disc_panel(look, host, Import::Japanese, width, moon),
        _ => {}
    }
}

pub fn option_row(look: &Look, screen: &mut Screen, host: &mut dyn Host, option: &Opt, width: f32) {
    let (launcher, settings, base) = (look.launcher, &screen.settings, &screen.base);
    let greyed = locked(option, base)
        || !launcher.needs_met(option, settings, base)
        || launcher.blocker(option, settings, base).is_some();
    look.ui.with_id(option.id, || {
        look.ui.disabled_if(greyed, || match option.kind {
            Kind::Toggle => {
                let top = look.ui.local_cursor().y;
                row_text(look, screen, host, option, width - look.u.px(80.0));
                let on = shown_value(look.launcher, screen, option) == b"on";
                if row_switch(look, "##toggle", option.id, on, width, top) {
                    let value = if on { "off" } else { "on" };
                    screen.settings.set(option.id, value);
                    // Whether to go online is kept even when the player then stays ashore. (Before the first Set
                    // Sail nothing is kept, and nothing is asked.)
                    #[cfg(feature = "new-version")]
                    if option.id == crate::options::NEW_VERSIONS {
                        host.keep_setting(option.id, value);
                    }
                }
            }
            Kind::Choice => {
                row_text(look, screen, host, option, width);
                look.gap(2.0);
                let (launcher, settings, base) = (look.launcher, &screen.settings, &screen.base);
                let can_be_made = |choice: &Choice| {
                    launcher.choice_met(choice, settings, base)
                        && launcher.choice_blocker(option, choice, settings, base).is_none()
                };
                let met: Vec<bool> = option.choices.iter().map(can_be_made).collect();
                let value = shown_value(look.launcher, screen, option);
                let chosen = look
                    .ui
                    .with_font(look.fonts.body, || look.choices(option.id, &option.choices, &met, value, moon(option.deck)));
                if let Some(chosen) = chosen {
                    screen.settings.set(option.id, chosen);
                }
            }
            Kind::File | Kind::Folder => path_row(look, screen, host, option, width),
        });
        look.gap(6.0);
        look.rule(width, 8.0);
    });
}
