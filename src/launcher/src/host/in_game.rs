//! The options opened over the stopped game (docs/launcher.md, "In the game"): the launcher's pages
//! that change how it plays. src/features/options/options_screen.cpp holds the game under them, calls
//! this each display frame and gives the game the command line the choices make.

use super::entry::{config, drawn, load, save_setting, settings_path};
use super::game::GameHost;
use super::system::{self, log, KeptLook};
use super::touch::TouchFeed;
use crate::imgui::Ui;
use crate::mods;
use crate::options::Deck;
use crate::paths::to_path;
use crate::rules::{locked, Launcher};
use crate::screen::{apply_style, Fonts, Host, Leave, Scale, Screen};
use crate::settings::{BaseArgs, Settings};
use std::cell::{Cell, RefCell};
use std::time::Instant;

/// On the command line the launcher makes, before the options it chose itself
/// (src/features/options/options.h).
pub const MARKER: &str = "--launcher-options";

/// The scene a run plays stays on its command line; no option stands for it.
const SCENE: &str = "--scene";

/// The pages while they are open.
struct Pages {
    launcher: Launcher,
    host: GameHost,
    screen: Screen,
    scene: Vec<Vec<u8>>,
    /// The settings as last kept in launcher.ini.
    kept: Settings,
    start: Instant,
    fonts: Fonts,
    scale: Scale,
    touch: TouchFeed,
    /// The buttons that opened the pages have been let go, and the controller moves round them.
    settled: bool,
    _look: KeptLook,
}

thread_local! {
    static PAGES: RefCell<Option<Pages>> = const { RefCell::new(None) };
    /// The deck the pages were last left on.
    static LAST_DECK: Cell<Deck> = const { Cell::new(Deck::Graphics) };
    /// The typefaces at the sizes a window has had, as ImGui keeps them.
    static FONTS: RefCell<Vec<(Scale, Fonts)>> = const { RefCell::new(Vec::new()) };
}

/// The command line in its three parts: what the player or a script gave, which decides its options;
/// what the launcher's settings made; and the scene.
fn parts(args: Vec<Vec<u8>>) -> (BaseArgs, Vec<Vec<u8>>, Vec<Vec<u8>>) {
    let marker = args.iter().position(|arg| arg == MARKER.as_bytes()).unwrap_or(args.len());
    let mut base = args;
    let mut made = base.split_off(marker);
    if !made.is_empty() {
        made.remove(0);
    }
    let scene = made.iter().position(|arg| arg == SCENE.as_bytes()).map(|at| made.split_off(at)).unwrap_or_default();
    (BaseArgs { args: base }, made, scene)
}

/// The size for the window as it is now: as the launcher has it, and grown to fill a bigger window
/// (the game's may be full screen where the launcher's was not).
fn scale_now(before: Scale) -> Scale {
    let size = system::touch_mouse::display_size();
    if size.x <= 0.0 || size.y <= 0.0 {
        return before;
    }
    let fills = (size.x / 1280.0).min(size.y / 720.0);
    let own = Scale::for_window(size.x, size.y, if system::handheld() { f32::MAX } else { 1.0 });
    // Steps, so a window dragged bigger doesn't ask for new typefaces every frame.
    Scale::new((own.factor().max(fills) * 8.0).round() / 8.0)
}

/// The typefaces at that size. No frame is open: ImGui takes new ones only then.
fn fonts_at(scale: Scale) -> Option<Fonts> {
    FONTS.with_borrow_mut(|all| {
        if all.is_empty() {
            let first = drawn()?;
            all.push((first.scale, first.fonts?));
        }
        if let Some((_, fonts)) = all.iter().find(|(size, _)| (size.factor() - scale.factor()).abs() < 0.01) {
            return Some(*fonts);
        }
        // SAFETY: this is ImGui's thread, between two frames; aurora builds the atlas again.
        let fonts = unsafe { Fonts::add(&system::font_files(), scale, system::pixel_density().unwrap_or(1.0)) }?;
        all.push((scale, fonts));
        Some(fonts)
    })
}

impl Pages {
    /// The command line the choices make.
    fn args(&self) -> Vec<Vec<u8>> {
        let mut args = self.screen.base.args.clone();
        args.push(MARKER.into());
        args.extend(self.launcher.settings_args(&self.screen.settings, &self.screen.base));
        args.extend(self.scene.iter().cloned());
        args
    }

    /// Keeps what changed since the last time. Whether anything had.
    fn keep(&mut self) -> bool {
        let settings = &self.screen.settings.values;
        let changed: Vec<_> = settings.iter().filter(|(id, value)| self.kept.values.get(*id) != Some(value)).collect();
        for (id, value) in &changed {
            save_setting(&String::from_utf8_lossy(id), value);
        }
        let any = !changed.is_empty();
        if any {
            self.kept = self.screen.settings.clone();
        }
        any
    }
}

/// Opens the pages on the options the game runs with: launcher.ini's, and `now`, the ones it says have
/// another value this moment ("id=value" lines: the cheats menu's rates, F11's full screen). The game's
/// whole command line as those have it.
pub fn open(args: Vec<Vec<u8>>, now: &[u8]) -> Option<Vec<Vec<u8>>> {
    let (base, made, scene) = parts(args);
    let mut settings = Settings::default();
    let _ = load(&mut settings, &settings_path()); // none saved: the initial ones
    let mut launcher = Launcher::new(config());
    let folder = match made.iter().chain(&base.args).position(|arg| arg == b"--scripts") {
        Some(at) => made.iter().chain(&base.args).nth(at + 1).cloned().unwrap_or_default(),
        None => [&system::user_folder()[..], b"scripts"].concat(),
    };
    launcher.set_languages(&mods::languages(&to_path(&folder)));
    let mut current = Settings::default();
    current.read(now);
    for (id, value) in current.values {
        let id = String::from_utf8_lossy(&id).into_owned();
        if launcher.find(&id).is_some_and(|option| !locked(option, &base)) {
            settings.set(&id, value);
        }
    }
    let Some(first) = drawn() else {
        log!(Error, "the launcher's typefaces did not load");
        return None;
    };
    let mut host = GameHost::new();
    // The disc decided the language as the game started; this is its answer, not the disc read again.
    host.in_game = Some(made.iter().any(|arg| arg == b"--language"));
    let look = KeptLook::keep();
    let pages = Pages {
        kept: settings.clone(),
        launcher,
        host,
        screen: Screen {
            settings,
            base,
            in_game: true,
            deck: LAST_DECK.get(),
            touch_layout_path: [&system::user_folder()[..], b"touch_layout.txt"].concat(),
            ..Screen::default()
        },
        scene,
        start: Instant::now(),
        fonts: first.fonts?,
        scale: first.scale,
        touch: TouchFeed::start(first.scale),
        settled: false,
        _look: look,
    };
    system::set_navigation(false);
    let args = pages.args();
    PAGES.set(Some(pages));
    Some(args)
}

/// Once a display frame, before it begins: the controller, the fingers and the window's size.
pub fn feed() {
    PAGES.with_borrow_mut(|pages| {
        let Some(pages) = pages else { return };
        pages.host.poll();
        if !pages.settled && system::pad::held().is_none() && !system::any_key_held() {
            pages.settled = true;
            pages.screen.focus_decks(); // the focus starts on the list of decks
        }
        system::set_navigation(pages.settled && !pages.host.capturing());
        let scale = scale_now(pages.scale);
        if (scale.factor() - pages.scale.factor()).abs() > 0.01 {
            if let Some(fonts) = fonts_at(scale) {
                (pages.fonts, pages.scale) = (fonts, scale);
                pages.touch = TouchFeed::start(scale);
            }
        }
        // SAFETY: this is ImGui's thread, between two frames.
        unsafe { apply_style(pages.scale, pages.launcher.config.handheld) };
        pages.touch.feed(pages.screen.touch_editor.is_some());
    });
}

pub fn key_down(scancode: i32) {
    PAGES.with_borrow_mut(|pages| {
        if let Some(pages) = pages {
            pages.host.key_down(scancode);
        }
    });
}

/// Draws the pages in the open frame. Whether the player goes back to the game.
pub fn draw() -> bool {
    PAGES.with_borrow_mut(|pages| {
        let Some(pages) = pages else { return true };
        pages.screen.time = pages.start.elapsed().as_secs_f64();
        // SAFETY: aurora is in an ImGui frame.
        let ui = unsafe { Ui::in_frame() };
        pages.screen.draw(&ui, pages.fonts, pages.scale, &mut pages.launcher, &mut pages.host) == Some(Leave::Sail)
    })
}

/// The command line the choices make, when one changed since the last call; the change is saved.
pub fn changed() -> Option<Vec<Vec<u8>>> {
    PAGES.with_borrow_mut(|pages| {
        let pages = pages.as_mut()?;
        pages.keep().then(|| pages.args())
    })
}

/// Makes a choice as the player would, for a run without hands: "id=value".
pub fn choose(choice: &[u8]) {
    PAGES.with_borrow_mut(|pages| {
        if let Some(pages) = pages {
            pages.screen.settings.read(choice);
        }
    });
}

pub fn close() {
    PAGES.with_borrow_mut(|pages| {
        if let Some(pages) = pages.take() {
            LAST_DECK.set(pages.screen.deck);
        }
    });
}

#[cfg(test)]
mod tests {
    use super::*;

    fn args(line: &str) -> Vec<Vec<u8>> {
        line.split_whitespace().map(Into::into).collect()
    }

    #[test]
    fn a_command_line_comes_apart_at_the_marker() {
        let (base, made, scene) = parts(args("--mute --launcher-options --disc a.iso --bloom=subtle --scene m01"));
        assert_eq!(base.args, args("--mute"));
        assert_eq!(made, args("--disc a.iso --bloom=subtle"));
        assert_eq!(scene, args("--scene m01"));
        let (base, made, scene) = parts(args("--disc a.iso"));
        assert_eq!(base.args, args("--disc a.iso"));
        assert!(made.is_empty() && scene.is_empty());
    }
}
