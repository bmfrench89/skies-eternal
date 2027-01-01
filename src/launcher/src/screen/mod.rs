//! The launcher's screen (docs/launcher.md): an animated sky with a ship crossing it, the Eternal
//! logo, the decks of options and the Set Sail button. It draws only: what it asks of the program
//! running it is `Host`.

mod controls;
mod driver;
mod host;
mod imports;
mod look;
mod mods;
mod news;
mod preparing;
mod rows;
mod scenes;
mod sky;

pub use driver::{Aim, Driver, Turn};
pub use host::{
    ControlRow, ControlsView, DiscImport, Host, Import, Listening, Phase, Status, OLD_OPENING_HINT,
};
pub use look::{apply_style, FontFiles, Fonts, Scale};
pub use preparing::draw_preparing;

use crate::imgui::{at, rgba, Part, Point, TouchEditor, Ui};
use crate::mods::Mod;
use crate::options::{Deck, SKY};
use crate::rules::{locked, Launcher};
use crate::scenes::Scene;
use crate::settings::{BaseArgs, Settings};
use crate::LOOKOUT_LINES;
use look::{moon, Look, CREAM, DECK_LOOKS, DIM, GOLD, PANEL};

/// The players' Discord server. A permanent invite (Endymion, 2026-12-10).
pub const DISCORD_URL: &str = "https://discord.gg/zcEmHNqPjn";

/// The port's website, where new versions are announced.
pub const WEBSITE_URL: &str = "https://www.skieseternal.com";

/// The newest release's page. GitHub leads it on to that release's own address.
#[cfg(feature = "new-version")]
pub const RELEASES_URL: &str = "https://github.com/itsendymion/skies-eternal/releases/latest";

/// A release's own address, up to its version.
#[cfg(feature = "new-version")]
pub const RELEASE_TAG_URL: &str = "https://github.com/itsendymion/skies-eternal/releases/tag/";

/// The title's picture: an `ImTextureID` the renderer knows, and its size.
#[derive(Clone, Copy, Debug)]
pub struct Logo {
    pub texture: u64,
    pub width: f32,
    pub height: f32,
}

/// How the launcher is left.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Leave {
    /// To the game.
    Sail,
    Quit,
}

/// The one option that is a thing to do before the game starts, not a way to play it.
const NOT_IN_GAME: &str = "import_card";

/// The launcher between frames.
pub struct Screen {
    pub settings: Settings,
    pub base: BaseArgs,
    pub deck: Deck,
    /// The options are open over the stopped game, whose picture the program has drawn behind them.
    pub in_game: bool,
    /// This build's: "v1.2.0", or git describe's.
    pub version: String,
    /// The newest version, when it is newer than this one.
    #[cfg(feature = "new-version")]
    pub newer: Option<crate::notes::Version>,
    /// Whether the launcher looks for one when the switch is on: not under a game launcher, which brings new
    /// versions itself, so the switch isn't shown.
    #[cfg(feature = "new-version")]
    pub looks_out: bool,
    /// CHANGELOG.md, the What's new deck's notes.
    pub whats_new: String,
    /// The folder whose `mods/` the Mods deck lists.
    pub scripts_folder: Vec<u8>,
    pub mods: Vec<Mod>,
    /// Set when the player switches or moves one.
    pub mods_changed: bool,
    pub scenes: Vec<Scene>,
    /// The one whose Watch was pressed, for `--scene`.
    pub scene: Option<&'static str>,
    pub logo: Option<Logo>,

    /// Seconds since the launcher opened.
    pub time: f64,
    /// When Set Sail was pressed.
    pub sail_time: Option<f64>,
    /// The first lookout line.
    pub lookout: usize,
    /// Put the keyboard's and the controller's focus on Set Sail at the start.
    pub focus_sail: bool,
    /// The keyboard's or the controller's focus is on the list of decks, or is being taken to the
    /// current one's row.
    pub(crate) walking_decks: bool,
    pub(crate) entering_decks: bool,
    /// Frames the focus is still put on the current deck's row (`focus_decks`).
    pub(crate) settling_decks: u8,
    /// Down was pressed in the options, and the focus is being taken to Set Sail.
    pub(crate) leaving_down: bool,
    pub(crate) entering_sail: bool,
    /// In the last frame drawn, the keyboard's or the controller's focus was in the options.
    pub(crate) in_options: bool,
    /// The focus goes to the first option in sight.
    pub(crate) entering_options: bool,
    /// Left out of the options or right out of the decks was pressed, with the focus on this item.
    pub(crate) crossing: Option<(Side, u32)>,
    /// How far down the What's new deck is being scrolled with the keyboard or the controller.
    pub(crate) reading_to: Option<f32>,

    /// How far into the night the sky is, 0 to 1; none before the first frame.
    pub night: Option<f32>,

    /// Where the touch controls' arrangement is kept (touch_layout.txt in the port's folder).
    pub touch_layout_path: Vec<u8>,
    /// Arranging the touch controls (Android's Controls deck): while it is open it fills the
    /// window. Written back when Done is pressed.
    pub touch_editor: Option<TouchEditor>,

    /// What a launcher script looks for in the next frame, and after it what was found (`Driver`).
    pub aim: Option<Aim>,
}

impl Default for Screen {
    fn default() -> Screen {
        Screen {
            settings: Settings::default(),
            base: BaseArgs::default(),
            deck: Deck::Setup,
            in_game: false,
            version: String::new(),
            #[cfg(feature = "new-version")]
            newer: None,
            #[cfg(feature = "new-version")]
            looks_out: true,
            whats_new: String::new(),
            scripts_folder: Vec::new(),
            mods: Vec::new(),
            mods_changed: false,
            scenes: Vec::new(),
            scene: None,
            logo: None,
            time: 0.0,
            sail_time: None,
            lookout: 0,
            focus_sail: true,
            walking_decks: false,
            entering_decks: false,
            settling_decks: 0,
            leaving_down: false,
            entering_sail: false,
            in_options: false,
            entering_options: false,
            crossing: None,
            reading_to: None,
            night: None,
            touch_layout_path: Vec::new(),
            touch_editor: None,
            aim: None,
        }
    }
}

/// Whether the settings can sail (a disc is chosen, no import running), and if not, why.
pub fn can_sail(launcher: &Launcher, settings: &Settings, base: &BaseArgs, host: &mut dyn Host) -> Result<(), String> {
    let mut running = |what| host.import_state(what).phase == Phase::Running;
    if running(Import::Textures) {
        return Err(
            "The Dreamcast textures are still coming aboard: let them finish, or cancel them under Graphics.".into()
        );
    }
    if running(Import::Music) {
        return Err("The Dreamcast music is still coming aboard: let it finish, or cancel it under Sound.".into());
    }
    if running(Import::European) || running(Import::Japanese) {
        return Err("A disc is still being imported: let it finish, or cancel it under Disc & Setup.".into());
    }
    let Some(disc) = launcher.find("disc") else {
        return Err(String::new());
    };
    if locked(disc, base) {
        return Ok(());
    }
    if launcher.get(settings, "disc").is_empty() {
        return Err("Every ship needs papers: choose your disc under Disc & Setup.".into());
    }
    match host.status(disc, settings) {
        Some(status) if !status.good => Err(status.text),
        _ => Ok(()),
    }
}

fn deck_header(look: &Look, deck: Deck, width: f32, time: f64) {
    let (ui, u) = (look.ui, look.u);
    let list = look.list();
    let p = ui.cursor();
    let glow = 0.7 + 0.3 * (time * 2.0).sin() as f32;
    // The mark's glow reaches past the options' window, into the panel's margin; above it only
    // as far as the header still is, once it scrolls away.
    let top = ui.window_top();
    let above = (u.px(16.0) - (top - p.y)).clamp(0.0, u.px(16.0));
    let mark = at(p.x + u.px(13.0), p.y + u.px(17.0));
    list.reaching(at(p.x - u.px(20.0), top - above), at(p.x + width, p.y + u.px(52.0)), || {
        sky::deck_mark(list, u, deck, mark, u.px(12.0), glow);
    });
    ui.set_cursor(at(p.x + u.px(36.0), p.y));
    look.heading(DECK_LOOKS[deck as usize].name);
    look.paragraph(look.fonts.body, DIM, width, DECK_LOOKS[deck as usize].intro);
    look.gap(6.0);
    let y = ui.cursor().y;
    list.line(at(p.x, y), at(p.x + width, y), GOLD.fade(0.5), u.px(1.5));
    look.gap(10.0);
}

/// The command line the settings make, at the foot of the first deck.
fn course_plotted(look: &Look, screen: &Screen, width: f32) {
    look.heading("Course plotted");
    let made = look.launcher.settings_args(&screen.settings, &screen.base);
    let mut line = Vec::new();
    for arg in screen.base.args.iter().chain(&made) {
        let quote: &[u8] = if arg.contains(&b' ') { b"\"" } else { b"" };
        line.extend([quote, arg, quote, b" "].concat());
    }
    let small = look.fonts.small;
    look.paragraph(small, DIM, width, "The command line these settings sail with, for the log book:");
    look.paragraph(small, CREAM, width, if line.is_empty() { b"(nothing yet)" } else { line.as_slice() });
}

/// The list of decks down the panel's left side.
fn deck_list(look: &Look, screen: &mut Screen, width: f32) {
    let (ui, u) = (look.ui, look.u);
    let list = look.list();
    let (android, in_game) = (look.launcher.config.android, screen.in_game);
    let decks = Deck::ALL.into_iter().filter(|deck| if in_game { deck.in_game() } else { deck.shown(android) });
    // Nine rows in the panel's height, with the spacing between them: shorter rows where it is
    // short (a handheld's).
    let rows = decks.clone().count() as f32;
    let spacing = ui.item_spacing().y * (rows - 1.0);
    let h = ((ui.available().y - u.px(4.0) - spacing) / rows).clamp(u.px(26.0), u.px(46.0));
    if screen.settling_decks > 0 {
        screen.settling_decks -= 1;
        (screen.entering_decks, screen.walking_decks) = (true, false);
    }
    // Coming from elsewhere, the focus lands on the nearest row. The deck stays as it is, and the focus is
    // taken to its row; only then does moving change it.
    let mut walking = false;
    for deck in decks {
        ui.with_index(deck as usize, || {
            let p = ui.cursor();
            if ui.invisible_button("##deck", at(width, h)) {
                screen.deck = deck;
                // Space or the controller's A goes in, as Right does. A click hides the nav cursor.
                screen.entering_options = ui.nav_visible();
            }
            look.mark("deck", deck.id());
            // A click gives its row the focus too, on its way to choosing the deck.
            if ui.item_focused() && ui.nav_visible() && !ui.left_held() {
                walking = true;
                if screen.walking_decks {
                    screen.deck = deck; // a controller walks the decks by moving onto them
                }
            }
            if screen.deck == deck && screen.entering_decks {
                ui.take_focus();
            }
            let current = screen.deck == deck;
            let hovered = ui.item_hovered();
            let end = at(p.x + width, p.y + h);
            if current {
                list.fill_rect(p, end, moon(deck).fade(0.16), u.px(10.0));
                let bar_end = at(p.x + u.px(4.0), p.y + h - u.px(10.0));
                list.fill_rect(at(p.x, p.y + u.px(10.0)), bar_end, moon(deck), u.px(2.0));
            } else if hovered {
                list.fill_rect(p, end, rgba(255, 255, 255, 0.06), u.px(10.0));
            }
            let glow = match (current, hovered) {
                (true, _) => 0.75 + 0.25 * (screen.time * 2.4).sin() as f32,
                (false, true) => 0.4,
                (false, false) => 0.0,
            };
            let mark = at(p.x + u.px(26.0), p.y + h * 0.5);
            sky::deck_mark(list, u, deck, mark, u.px(if current { 11.0 } else { 9.0 }), glow);
            ui.with_font(look.fonts.heading, || {
                let place = at(p.x + u.px(48.0), p.y + (h - ui.line_height()) * 0.5);
                let colour = if current { CREAM } else { CREAM.fade(0.8) };
                list.text(place, colour, DECK_LOOKS[deck as usize].name);
            });
            #[cfg(feature = "new-version")]
            if deck == Deck::News && news::newer_version(look.launcher, screen).is_some() {
                news::badge(look, at(end.x - u.px(8.0), p.y + h * 0.5));
            }
        });
    }
    if screen.entering_decks {
        screen.walking_decks = true;
    } else if !walking {
        screen.walking_decks = false;
    }
    let arrived = walking && !screen.walking_decks;
    // Under a deck's last option is Set Sail, but ImGui may find a deck's row nearer.
    screen.entering_sail = arrived && screen.leaving_down;
    screen.entering_decks = arrived && !screen.leaving_down;
    screen.leaving_down = false;
}

/// A button that draws its own ring when it has the focus, in place of ImGui's outline.
fn own_ring(ui: &Ui, button: impl FnOnce() -> bool) -> bool {
    ui.with_colours(&[(Part::NavCursor, rgba(0, 0, 0, 0.0))], button)
}

/// A big gold button with a gentle shine sweeping across it.
fn sail_button(look: &Look, label: &str, size: Point, time: f64, enabled: bool, night: f32) -> bool {
    let (ui, u) = (look.ui, look.u);
    let list = look.list();
    let p = ui.cursor();
    let pressed = own_ring(ui, || ui.invisible_button("##sail", size)) && enabled;
    ui.disabled_if(!enabled, || look.mark("sail", ""));
    let hovered = ui.item_hovered() && enabled;
    let held = ui.item_active() && enabled;
    let lift = u.px(match (held, hovered) {
        (true, _) => 1.0,
        (false, true) => -2.0,
        (false, false) => 0.0,
    });
    let a = at(p.x, p.y + lift);
    let b = at(p.x + size.x, p.y + size.y + lift);
    let alpha = (if enabled { 1.0 } else { 0.45 }) * ui.alpha();
    let shadow = |corner: Point| at(corner.x + u.px(2.0), corner.y + u.px(5.0));
    list.fill_rect(shadow(a), shadow(b), rgba(0, 0, 0, 0.25 * alpha), u.px(14.0));
    list.fill_rect(a, b, rgba(226, 152, 42, alpha), u.px(14.0));
    list.fill_rect_round_top(a, at(b.x, a.y + size.y * 0.55), rgba(255, 210, 104, alpha), u.px(14.0));
    list.rect(a, b, rgba(255, 244, 200, alpha), u.px(14.0), u.px(2.0));
    if enabled {
        let sweep = (time * 0.45 % 1.6) as f32 - 0.3;
        let x = a.x + sweep * size.x;
        if x > a.x - u.px(20.0) && x < b.x {
            let shine = [at(x, a.y), at(x + u.px(26.0), a.y), at(x + u.px(6.0), b.y), at(x - u.px(20.0), b.y)];
            list.clipped(a, b, || list.fill_convex(&shine, rgba(255, 255, 255, 0.35)));
        }
    }
    if ui.item_focused() && ui.nav_visible() {
        // Navy, not white: Set Sail sits on the pale cloud sea. By night the sea is navy, and it is cream.
        let out = u.px(5.0);
        let ring = rgba(20, 44, 92, 0.9).mix(CREAM.fade(0.9), night);
        list.rect(at(a.x - out, a.y - out), at(b.x + out, b.y + out), ring, u.px(18.0), u.px(3.0));
    }
    ui.with_font(look.fonts.title, || {
        let words = ui.text_size(label);
        let place = at(a.x + (size.x - words.x) * 0.5, a.y + (size.y - words.y) * 0.5);
        list.text(at(place.x + u.px(1.0), place.y + u.px(2.0)), rgba(140, 80, 10, 0.5 * alpha), label);
        list.text(place, rgba(60, 30, 4, alpha), label);
    });
    pressed
}

/// Where the panel goes, and how it is laid out.
struct Layout {
    /// A window smaller than the 1280x720 layout in the launcher's own units (a handheld, whose
    /// text is grown past what fits that layout): a smaller logo and footer, and the panel takes
    /// the width.
    compact: bool,
    logo_size: Point,
    /// The panel's corners.
    a: Point,
    b: Point,
}

impl Layout {
    fn new(u: Scale, size: Point, logo: Option<Logo>) -> Layout {
        let compact = size.x < u.px(1180.0) || size.y < u.px(660.0);
        let pick = |small, large| u.px(if compact { small } else { large });
        let logo_width = pick(250.0, 460.0).min(size.x * if compact { 0.26 } else { 0.36 });
        let logo_height = logo.map_or(0.0, |logo| logo_width * logo.height / logo.width);
        let width = if compact { size.x - u.px(24.0) } else { (size.x - u.px(48.0)).min(u.px(1080.0)) };
        let mut a = at((size.x - width) * 0.5, pick(6.0, 14.0) + logo_height);
        let b = at(a.x + width, size.y - pick(70.0, 100.0));
        let least = pick(240.0, 300.0);
        if b.y - a.y < least {
            a.y = b.y - least;
        }
        Layout { compact, logo_size: at(logo_width, logo_height), a, b }
    }
}

fn draw_logo(look: &Look, layout: &Layout, logo: Logo, size: Point, time: f64, fade: f32) {
    // Floating a little.
    let (y, sway) = if layout.compact { (4.0, 2.0) } else { (10.0, 3.0) };
    let a = at((size.x - layout.logo_size.x) * 0.5, look.u.px(y + (time * 1.1).sin() as f32 * sway));
    let b = at(a.x + layout.logo_size.x, a.y + layout.logo_size.y);
    look.list().image(logo.texture, a, b, rgba(255, 255, 255, fade));
}

fn draw_panel(look: &Look, layout: &Layout, fade: f32) {
    let (list, u, a, b) = (look.list(), look.u, layout.a, layout.b);
    let shadow = |corner: Point| at(corner.x + u.px(4.0), corner.y + u.px(8.0));
    list.fill_rect(shadow(a), shadow(b), rgba(10, 30, 70, 0.25 * fade), u.px(18.0));
    list.fill_rect(a, b, PANEL.fade(fade), u.px(18.0));
    list.rect(a, b, GOLD.fade(0.85 * fade), u.px(18.0), u.px(2.0));
    let inner = u.px(5.0);
    let (inner_a, inner_b) = (at(a.x + inner, a.y + inner), at(b.x - inner, b.y - inner));
    list.rect(inner_a, inner_b, GOLD.fade(0.25 * fade), u.px(14.0), u.px(1.0));
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(crate) enum Side {
    Decks,
    Options,
}

/// ImGui moves the focus sideways only to something level with it, and the decks' rows are rarely
/// level with an option. When a press has moved nothing, the focus is taken across.
fn cross_over(ui: &Ui, screen: &mut Screen) {
    if let Some((to, from)) = screen.crossing.take() {
        if ui.nav_item() == from {
            screen.entering_decks = to == Side::Decks;
            screen.entering_options = to == Side::Options;
        }
    }
}

/// The current deck: its header, its options, and what is its own.
fn draw_deck(look: &Look, screen: &mut Screen, host: &mut dyn Host, width: f32) {
    let deck = screen.deck;
    // Where the window begins, however far it is scrolled.
    let top = look.ui.window_top();
    deck_header(look, deck, width, screen.time);
    if deck == Deck::News {
        look.ui.focus_next_item_if(std::mem::take(&mut screen.entering_options));
        #[cfg(feature = "new-version")]
        news::newer(look, screen, host, width);
        news::links(look, host, width);
    }
    for option in look.launcher.options().iter().filter(|option| option.deck == deck) {
        if screen.in_game && option.id == NOT_IN_GAME {
            continue;
        }
        #[cfg(feature = "new-version")]
        if option.id == crate::options::NEW_VERSIONS && !screen.looks_out {
            continue;
        }
        if option.id == "scripts_folder" {
            // The mod list comes right after the scripts switch, the modders' folders after it.
            mods::mods_section(look, screen, host, width);
            mods::makers_heading(look, width);
        }
        if screen.entering_options && look.ui.cursor().y >= top {
            look.ui.focus_next_item();
            screen.entering_options = false;
        }
        rows::option_row(look, screen, host, option, width);
    }
    look.ui.focus_next_item_if(std::mem::take(&mut screen.entering_options));
    match deck {
        Deck::Controls => {
            if look.launcher.config.android {
                controls::touch_section(look, screen, width);
            }
            controls::controls_section(look, host, width, screen.time);
        }
        Deck::Cutscenes => {
            let ready = can_sail(look.launcher, &screen.settings, &screen.base, host).is_ok();
            scenes::scenes_section(look, screen, width, ready);
        }
        Deck::Setup => course_plotted(look, screen, width),
        Deck::News => news::changelog(look, screen, width),
        _ => {}
    }
    look.gap(10.0);
}

/// Keyboard and controller focus starts on Set Sail (the last item), so Enter, Space or the
/// controller's A sails straight away. A `focus_last_item` before the button on the first frame
/// lost to ImGui's nav init, which took the window's first item (Stay ashore, which quits): so Set
/// Sail is the window's default focus, and focus is asked for again until it holds (or a second
/// passes, so it never fights the player). ImGui activates only under a visible nav cursor, which
/// focus given by the API leaves hidden, so it is shown; a mouse click hides it again.
fn focus_sail(ui: &Ui, screen: &mut Screen) {
    ui.item_default_focus();
    if !screen.focus_sail {
        return;
    }
    if ui.item_focused() {
        ui.show_nav_cursor();
        screen.focus_sail = false;
    } else if screen.time > 1.0 {
        screen.focus_sail = false;
    } else {
        ui.focus_last_item();
    }
}

/// The lookout's line, or the crew at work while shaders compile, between `left` and `right`.
fn footer_line(
    look: &Look,
    size: Point,
    (line, needed): (&str, bool),
    y: f32,
    (left, right): (f32, f32),
    fade: f32,
    night: f32,
) {
    // Centred on the window, moved right to clear the buttons where it would run into them; in the
    // small font when even the gap is too narrow (a phone).
    let mut font = look.fonts.body;
    let mut width = look.ui.font_text_size(font, line).x;
    if width > right - left {
        font = look.fonts.small;
        width = look.ui.font_text_size(font, line).x;
    }
    // Where even that is too wide (640x480), the lookout's is left out, and what the player needs to know
    // goes on more than one line.
    let gap = right - left;
    if width > gap && !needed {
        return;
    }
    let mut rows = vec![String::new()];
    for word in line.split_whitespace() {
        let row = rows.last_mut().unwrap();
        let longer = if row.is_empty() { word.to_owned() } else { format!("{row} {word}") };
        if row.is_empty() || look.ui.font_text_size(font, &longer).x <= gap {
            *row = longer;
        } else {
            rows.push(word.to_owned());
        }
    }
    let (list, u) = (look.list(), look.u);
    let height = look.ui.font_text_size(font, line).y;
    let mut y = y - (rows.len() - 1) as f32 * height * 0.5;
    for row in &rows {
        let width = look.ui.font_text_size(font, row).x;
        let x = ((size.x - width) * 0.5).min(right - width).max(left);
        list.font_text(font, at(x + u.px(1.0), y + u.px(1.0)), rgba(20, 40, 80, 0.55), row);
        let words = rgba(36, 70, 128, fade).mix(rgba(222, 232, 250, fade), night);
        list.font_text(font, at(x, y), words, row);
        y += height;
    }
}

/// The night the player chose, or the system's.
pub fn chosen_night(settings: &Settings, system_dark: impl FnOnce() -> bool) -> bool {
    match settings.values.get(SKY.as_bytes()).map(Vec::as_slice) {
        Some(b"night") => true,
        Some(b"day") => false,
        _ => system_dark(),
    }
}

fn wants_night(screen: &Screen, host: &mut dyn Host) -> bool {
    chosen_night(&screen.settings, || host.system_dark())
}

/// The sky button, a small round one in the window's corner: night by day, day by night.
fn sky_button(look: &Look, screen: &mut Screen, host: &mut dyn Host, size: Point) {
    let (ui, u) = (look.ui, look.u);
    let (list, side) = (look.list(), u.px(36.0));
    let p = at(size.x - side - u.px(14.0), u.px(12.0));
    let night = wants_night(screen, host);
    ui.set_cursor(p);
    if own_ring(ui, || ui.invisible_button("##sky", at(side, side))) {
        let sky = if night { "day" } else { "night" };
        screen.settings.set(SKY, sky);
        host.keep_setting(SKY, sky);
    }
    let c = at(p.x + side * 0.5, p.y + side * 0.5);
    let hovered = ui.item_hovered();
    let focused = ui.item_focused() && ui.nav_visible();
    list.fill_circle(c, side * 0.5, rgba(13, 32, 64, if hovered { 0.75 } else { 0.45 }).fade(ui.alpha()), 32);
    let edge = if hovered || focused { CREAM } else { GOLD.fade(0.6) };
    list.circle(c, side * 0.5, edge.fade(ui.alpha()), 32, u.px(if focused { 3.0 } else { 1.5 }));
    sky::sky_mark(list, u, c, u.px(10.0), night, CREAM.fade(ui.alpha()));
    look.small_tooltip(if night { "Bring back the day" } else { "Bring on the night" });
}

/// In the game, the bar under the panel: how changes come, and the way back.
fn draw_way_back(look: &Look, screen: &mut Screen, layout: &Layout, size: Point) {
    const LINE: &str = "Your changes are kept, and show once you're back in the game.";
    let (ui, u, compact) = (look.ui, look.u, layout.compact);
    let back_size = if compact { u.at(270.0, 50.0) } else { u.at(300.0, 56.0) };
    let bar_y = layout.b.y + u.px(if compact { 10.0 } else { 16.0 });
    ui.set_cursor(at(layout.b.x - back_size.x, bar_y));
    if sail_button(look, "Back to the game", back_size, screen.time, true, 1.0) {
        screen.sail_time = Some(screen.time);
    }
    if std::mem::take(&mut screen.entering_sail) {
        ui.take_focus();
    }
    if ui.nav_visible() && ui.item_focused() && ui.up_pressed() {
        screen.entering_decks = true;
    }
    let gap = (layout.a.x + u.px(8.0), layout.b.x - back_size.x - u.px(14.0));
    let y = size.y - u.px(if compact { 38.0 } else { 48.0 });
    footer_line(look, size, (LINE, true), y, gap, 1.0, 1.0);
}

/// The panel and the bar under it. Whether the player chose to stay ashore.
fn draw_window(look: &Look, screen: &mut Screen, host: &mut dyn Host, hurry: f32) -> bool {
    let (ui, u) = (look.ui, look.u);
    let size = ui.display_size();
    let list = look.list();
    let fade = 1.0 - hurry;
    let time = screen.time;
    let night = screen.night.unwrap_or(0.0);
    let layout = Layout::new(u, size, screen.logo);
    let (a, b, compact) = (layout.a, layout.b, layout.compact);
    if let Some(logo) = screen.logo {
        draw_logo(look, &layout, logo, size, time, fade);
    }
    if fade > 0.0 {
        draw_panel(look, &layout, fade);
    }

    let (mut quit, mut ready, mut gap_left) = (false, Ok(()), 0.0);
    let sail_size = if compact { u.at(200.0, 50.0) } else { u.at(230.0, 56.0) };
    ui.with_alpha(fade, || {
        if !screen.in_game {
            sky_button(look, screen, host, size);
        }
        cross_over(ui, screen);
        let moves = ui.nav_visible() && !host.capturing();
        let list_w = u.px(if compact { 214.0 } else { 250.0 });
        ui.set_cursor(at(a.x + u.px(16.0), a.y + u.px(18.0)));
        ui.child("##decks", at(list_w, b.y - a.y - u.px(36.0)), false, || deck_list(look, screen, list_w));
        if moves && screen.walking_decks && ui.right_pressed() {
            screen.crossing = Some((Side::Options, ui.nav_item()));
        }
        let split = a.x + list_w + u.px(30.0);
        list.line(at(split, a.y + u.px(22.0)), at(split, b.y - u.px(22.0)), GOLD.fade(0.35 * fade), u.px(1.0));

        let corner = at(a.x + list_w + u.px(50.0), a.y + u.px(16.0));
        let deck_size = at(b.x - corner.x - u.px(14.0), b.y - corner.y - u.px(12.0));
        ui.set_cursor(corner);
        // Each deck is its own scrolled window, so it keeps its own place: another deck opens where
        // it was left (at the top the first time), not where this one was scrolled to.
        ui.with_index(screen.deck as usize, || {
            ui.child("##options", deck_size, true, || {
                draw_deck(look, screen, host, deck_size.x - u.px(26.0));
                if moves && ui.window_focused() && ui.left_pressed() {
                    screen.crossing = Some((Side::Decks, ui.nav_item()));
                }
                screen.leaving_down = moves && ui.window_focused() && ui.down_pressed();
                screen.in_options = moves && ui.window_focused();
            });
        });

        if screen.in_game {
            draw_way_back(look, screen, &layout, size);
            return;
        }

        // Stay ashore and the Discord button on the left, Set Sail on the right.
        let bar_y = b.y + u.px(if compact { 10.0 } else { 16.0 });
        ready = can_sail(look.launcher, &screen.settings, &screen.base, host);
        ui.set_cursor(at(a.x, bar_y + u.px(if compact { 5.0 } else { 8.0 })));
        quit = look.small_button("Stay ashore");
        look.mark("stay", "");
        look.beside(12.0);
        if look.discord_button(if compact { "Discord" } else { "Join us on Discord" }, 40.0) {
            host.open_url(DISCORD_URL.as_bytes());
        }
        look.small_tooltip(&format!("Opens the Skies Eternal Discord in your browser: {DISCORD_URL}"));
        gap_left = ui.item_right() + u.px(14.0);
        ui.set_cursor(at(b.x - sail_size.x, bar_y));
        if sail_button(look, "Set Sail!", sail_size, time, ready.is_ok() && screen.sail_time.is_none(), night) {
            screen.sail_time = Some(time);
        }
        if std::mem::take(&mut screen.entering_sail) {
            ui.take_focus();
        }
        // Up is the deck list at every size of window; ImGui may find an option nearer.
        if moves && ui.item_focused() && ui.up_pressed() {
            screen.entering_decks = true;
        }
        focus_sail(ui, screen);
        if let Err(why) = &ready {
            if ui.item_hovered() {
                ui.set_tooltip(why);
            }
        }
    });

    if screen.in_game {
        return false;
    }
    let queued = host.shaders_queued();
    let crew;
    let newer = news::newer_line(look.launcher, screen);
    let line = match &ready {
        Err(why) => why,
        Ok(()) if queued > 0 => {
            let s = if queued == 1 { "" } else { "s" };
            crew = format!("The crew is caulking the hull: {queued} shader{s} to go.");
            &crew
        }
        Ok(()) if newer.is_some() => newer.as_deref().unwrap_or_default(),
        Ok(()) => LOOKOUT_LINES[(screen.lookout + (time / 9.0) as usize) % LOOKOUT_LINES.len()],
    };
    let needed = ready.is_err() || queued > 0;
    let gap_right = b.x - sail_size.x - u.px(14.0);
    let y = size.y - u.px(if compact { 38.0 } else { 28.0 });
    footer_line(look, size, (line, needed), y, (gap_left, gap_right), fade, night);
    quit
}

impl Screen {
    /// Puts the keyboard's and the controller's focus on the current deck's row. For a few frames: on the
    /// first ones ImGui gives it to the window's first item.
    pub fn focus_decks(&mut self) {
        self.settling_decks = 4;
    }

    /// Draws one frame, `scale` as big as in a 1280x720 window. How the player leaves, once the
    /// departure has played or they quit.
    pub fn draw(
        &mut self,
        ui: &Ui,
        fonts: Fonts,
        scale: Scale,
        launcher: &mut Launcher,
        host: &mut dyn Host,
    ) -> Option<Leave> {
        if self.touch_editor.is_some() {
            let size = launcher.get(&self.settings, "touch_size").to_vec();
            controls::edit_touch_controls(ui, self, &size, fonts, scale);
            return None;
        }
        launcher.disc_european = host.disc_european();
        let aim = self.aim.take();
        let look = Look { ui, launcher, fonts, u: scale, aim: aim.as_ref() };
        if self.in_game {
            // ImGui has taken the focus out of the options by the frame that sees B.
            let was_in_options = self.in_options;
            ui.screen("##launcher", || draw_window(&look, self, host, 0.0));
            self.aim = aim;
            let back = ui.back_pressed() && !host.capturing();
            if back && was_in_options {
                self.focus_decks(); // out to the list first, as A came in
                return None;
            }
            return (back || self.sail_time.take().is_some()).then_some(Leave::Sail);
        }
        let size = ui.display_size();
        let sailing = |screen: &Screen| screen.sail_time.map(|start| screen.time - start);
        let hurry = sailing(self).map_or(0.0, |since| (since / 0.8).min(1.0) as f32);

        let dusk = if wants_night(self, host) { 1.0 } else { 0.0 };
        let night = match self.night {
            // About a second from one to the other.
            Some(now) => now + (dusk - now).clamp(-ui.delta_time() * 1.2, ui.delta_time() * 1.2),
            None => dusk,
        };
        self.night = Some(night);

        let sky = ui.background_list();
        sky::draw_sky(sky, scale, size, self.time, hurry, night);
        sky::draw_ship(sky, scale, size, self.time, sailing(self), night);
        let mut leave = ui.screen("##launcher", || draw_window(&look, self, host, hurry)).then_some(Leave::Quit);
        self.aim = aim;

        if let Some(since) = sailing(self) {
            // The departure: the ship leaves, the clouds rush, the sky goes white (by night, dark).
            let white = ((since - 0.5) / 0.7) as f32;
            if white > 0.0 {
                let end = rgba(255, 255, 255, white).mix(rgba(8, 14, 34, white), night);
                ui.foreground_list().fill_rect(at(0.0, 0.0), size, end, 0.0);
            }
            if since >= 1.25 {
                leave = Some(Leave::Sail);
            }
        } else if ui.escape_pressed() && !host.capturing() {
            leave = Some(Leave::Quit);
        }
        leave
    }
}
