//! What the game calls (include/skies_launcher.h), and the launcher from start to end.

use super::game::GameHost;
use super::system::{self, log, show, DiscId, KeptLook, Picture};
use super::touch::TouchFeed;
#[cfg(feature = "new-version")]
use super::new_version;
use super::{dreamcast, finding, in_game};
use crate::imgui::{self, Font, Ui};
#[cfg(feature = "new-version")]
use crate::options::NEW_VERSIONS;
use crate::options::{Deck, Platform, SEEN_VERSION, SHOW_EVERY_TIME};
use crate::paths::{from_path, to_path};
use crate::rules::{locked, Config, Launcher};
use crate::screen::{apply_style, can_sail, chosen_night, draw_preparing, Fonts, Leave, Logo, Driver, Scale, Screen, Turn};
use crate::settings::{BaseArgs, Settings};
use crate::{mods, notes, scenes, script, LOOKOUT_LINES};
use std::ffi::{c_char, c_int, c_void, CStr, CString};
use std::path::{Path, PathBuf};
use std::sync::{Mutex, PoisonError};
use std::time::{Duration, Instant, SystemTime};

/// Set for the start after a scene (`skies_restart_launcher`, src/host/log.c), and cleared here.
const BACK_FROM_SCENE: &str = "SKIES_LAUNCHER_DECK";

/// How many lines of its script the launcher had done when it left for the game, for the start after a
/// scene; cleared here too.
const SCRIPT_DONE: &str = "SKIES_LAUNCHER_SCRIPT_DONE";

/// No vsync here (the game paces itself), so the launcher is held to about 60 frames a second.
const FRAME: Duration = Duration::from_nanos(16_666_666);

/// How the launcher draws, from when ImGui starts.
#[derive(Clone, Copy)]
pub struct Drawn {
    pub fonts: Option<Fonts>,
    pub scale: Scale,
}

static DRAWN: Mutex<Option<Drawn>> = Mutex::new(None);

/// The screen shown while the game makes the disc's scripts ready, from its first frame.
struct Preparing {
    start: Instant,
    night: bool,
    /// When the last frame was drawn.
    last: Option<Instant>,
}

static PREPARING: Mutex<Option<Preparing>> = Mutex::new(None);

/// Time spent here is taken from the work it shows, so a frame is drawn about 30 times a second.
const PREPARING_FRAME: Duration = Duration::from_millis(33);

pub fn drawn() -> Option<Drawn> {
    *DRAWN.lock().unwrap_or_else(PoisonError::into_inner)
}

/// launcher.ini in the port's own folder, or SKIES_LAUNCHER_SETTINGS (a test's own file).
pub fn settings_path() -> PathBuf {
    if let Some(path) = std::env::var_os("SKIES_LAUNCHER_SETTINGS") {
        return path.into();
    }
    to_path(&[&system::user_folder()[..], b"launcher.ini"].concat())
}

pub fn config() -> Config {
    Config {
        platform: Platform::HERE,
        android: cfg!(target_os = "android"),
        // Read before the options are made: some start differently there.
        handheld: system::handheld(),
    }
}

/// Changes one saved setting.
pub fn save_setting(id: &str, value: &[u8]) {
    let path = settings_path();
    let mut settings = Settings::default();
    let _ = load(&mut settings, &path); // the first one makes the file
    settings.set(id, value);
    save(&settings, &path);
}

/// The same while the launcher is open. Before the first Set Sail there is no file, and making one
/// would end the first run: the choice waits for it then, like the others.
pub fn keep_setting(id: &str, value: &[u8]) {
    if settings_path().exists() {
        save_setting(id, value);
    }
}

/// Reads launcher.ini; a portable download's paths inside its folder are where the folder is now.
pub fn load(settings: &mut Settings, path: &Path) -> std::io::Result<()> {
    settings.load(path)?;
    if let Some(folder) = system::portable_folder() {
        settings.moved_to(&folder);
    }
    Ok(())
}

fn save(settings: &Settings, path: &Path) {
    let saved = match system::portable_folder() {
        Some(folder) => settings.movable(&folder).save(path),
        None => settings.save(path),
    };
    if let Err(why) = saved {
        log!(Warning, "could not save {}: {why}", path.display());
    }
}

/// `--launcher-record <file>`: adds the launcher's flags to the end of the file's first line (play.sh's
/// argsN.txt, the flags a session replays with).
fn record(path: &Path, args: &[Vec<u8>]) {
    let text = std::fs::read(path).unwrap_or_default();
    let mut line = text.split(|c| *c == b'\n').next().unwrap_or_default().to_vec();
    for arg in args {
        if !line.is_empty() {
            line.push(b' ');
        }
        line.extend(arg);
    }
    line.push(b'\n');
    if let Err(why) = std::fs::write(path, line) {
        log!(Warning, "could not write {}: {why}", path.display());
    }
}

/// The logo at about twice the width it is drawn, averaged down from the 4K-window copy the title
/// screen uses (ImGui samples without mipmaps).
fn load_logo() -> Option<Logo> {
    let full = system::logo()?;
    let picture = shrink(&full, if full.width >= 2200 { 2 } else { 1 });
    let texture = system::add_texture(&picture);
    Some(Logo { texture, width: picture.width as f32, height: picture.height as f32 })
}

fn shrink(from: &Picture, factor: usize) -> Picture {
    let (width, height) = (from.width / factor, from.height / factor);
    let mut rgba = Vec::with_capacity(width * height * 4);
    for y in 0..height {
        for x in 0..width {
            // Averaged with premultiplied alpha, so transparent pixels don't darken the edge.
            let mut sum = [0u32; 4];
            for row in y * factor..(y + 1) * factor {
                let start = (row * from.width + x * factor) * 4;
                for pixel in from.rgba[start..start + factor * 4].chunks_exact(4) {
                    let alpha = u32::from(pixel[3]);
                    for (sum, part) in sum.iter_mut().zip(&pixel[..3]) {
                        *sum += u32::from(*part) * alpha;
                    }
                    sum[3] += alpha;
                }
            }
            let [r, g, b, alpha] = sum;
            rgba.extend([r, g, b].map(|part| part.checked_div(alpha).unwrap_or(0) as u8));
            rgba.push((alpha / (factor * factor) as u32) as u8);
        }
    }
    Picture { width, height, rgba }
}

/// The command line as the launcher reads it.
#[derive(Default)]
struct Asked {
    /// What is left for the game.
    base: BaseArgs,
    /// `--launcher`: open the window.
    window: bool,
    /// `--play`: go straight on.
    play: bool,
    record: Option<Vec<u8>>,
    /// `--launcher-script`.
    script: Option<Vec<u8>>,
}

fn read_command_line(args: impl IntoIterator<Item = Vec<u8>>) -> Asked {
    let mut asked = Asked::default();
    let mut args = args.into_iter().peekable();
    while let Some(arg) = args.next() {
        // What the launcher chose before a soft reset: it chooses again.
        if arg == in_game::MARKER.as_bytes() {
            break;
        }
        match arg.as_slice() {
            b"--launcher" => asked.window = true,
            b"--play" => asked.play = true,
            b"--no-launcher" => {}
            b"--launcher-script" if args.peek().is_some() => asked.script = args.next(),
            b"--launcher-record" if args.peek().is_some() => asked.record = args.next(),
            _ => asked.base.args.push(arg),
        }
    }
    asked
}

fn wanted(args: &[Vec<u8>]) -> bool {
    // Whatever else is there: run.py adds --background, which has no launcher otherwise.
    if args.iter().any(|arg| arg == b"--launcher-script") {
        return true;
    }
    let mut disc = false;
    for arg in args {
        match arg.as_slice() {
            // --play: the launcher's saved settings, without its window (docs/launchers.md).
            b"--launcher" | b"--play" => return true,
            b"--no-launcher" | b"--background" | b"--help" => return false,
            _ => disc |= arg == b"--disc" || arg.starts_with(b"--disc="),
        }
    }
    !disc
}

/// The script the launcher does by itself (docs/launcher.md, "A script"). main has seen to it that it has a
/// folder of its own, RECOMPLAUNCHER_DATA.
fn read_script(path: &[u8]) -> Result<Driver, String> {
    let done = std::env::var(SCRIPT_DONE).ok().and_then(|done| done.parse().ok()).unwrap_or(0);
    std::env::remove_var(SCRIPT_DONE);
    let text = std::fs::read_to_string(to_path(path)).map_err(|why| format!("{}: {why}", show(path)))?;
    Ok(Driver::new(script::read(&text)?, done))
}

/// How the launcher ended.
enum End {
    /// The game's command line, without the program's name.
    Sail(Vec<Vec<u8>>),
    Ashore,
    /// A script's line could not be done.
    Failed,
}

/// The launcher for one start of the game.
struct Run {
    launcher: Launcher,
    host: GameHost,
    screen: Screen,
    /// The port's own scripts folder, where the bundled mods go.
    own_scripts: Vec<u8>,
    driver: Option<Driver>,
    /// How this run finds out whether a newer version is out, and the answer on its way.
    #[cfg(feature = "new-version")]
    look: Option<new_version::Look>,
    #[cfg(feature = "new-version")]
    looking: Option<new_version::Looking>,
}

impl Run {
    /// Whether the command line leaves the option to the player.
    fn is_open(&self, id: &str) -> bool {
        self.launcher.find(id).is_some_and(|option| !locked(option, &self.screen.base))
    }

    fn setting(&self, id: &str) -> &[u8] {
        self.launcher.get(&self.screen.settings, id)
    }

    /// Fills in what the player has put where the game looks: the font, the disc, and folders.
    fn find_things(&mut self) {
        if self.is_open("font") && !finding::readable(self.setting("font")) {
            self.host.found_font = finding::font();
            if let Some((path, _)) = &self.host.found_font {
                log!(Info, "font found at {}", show(path));
                self.screen.settings.set("font", path.clone());
            } else {
                log!(
                    Info,
                    "font_western.bin not found beside the game, in the folder it started from or in Dolphin's GC \
                     folder: the player chooses it"
                );
            }
        }
        if self.is_open("disc") && !finding::readable(self.setting("disc")) {
            if let Some(path) = finding::disc() {
                log!(Info, "disc found at {}", show(&path));
                self.screen.settings.set("disc", path);
            }
        }
        // Folders copied into the port's own folder under these names (on Android, the way to give them
        // without All files access and the folder picker).
        for (id, name) in [
            ("textures", "textures"),
            ("lip_sync", "lipsync"),
            ("dreamcast_music", "dcmusic"),
            ("dreamcast_textures", "dctextures"),
        ] {
            if !self.is_open(id) || !self.setting(id).is_empty() {
                continue;
            }
            let folder = to_path(&[&system::user_folder(), name.as_bytes()].concat());
            if std::fs::read_dir(&folder).is_ok_and(|mut inside| inside.next().is_some()) {
                log!(Info, "{id} found at {}", folder.display());
                self.screen.settings.set(id, from_path(&folder));
            }
        }
    }

    fn scripts_folder(&self) -> Vec<u8> {
        let given = self.screen.base.value("--scripts");
        let chosen = self.setting("scripts_folder");
        if !given.is_empty() {
            given.into()
        } else if !chosen.is_empty() && self.setting("scripts_folder.use") != b"off" {
            chosen.into()
        } else {
            self.own_scripts.clone()
        }
    }

    /// Lists the scripts folder's mods, when it is another one than before.
    fn read_mods(&mut self) {
        let folder = self.scripts_folder();
        if folder == self.screen.scripts_folder {
            return;
        }
        if folder == self.own_scripts {
            system::install_bundled_mods(&folder);
        }
        (self.screen.mods, _) = mods::read(&to_path(&folder));
        self.launcher.set_languages(&mods::languages(&to_path(&folder)));
        self.screen.mods_changed = false;
        self.screen.scripts_folder = folder;
    }

    /// Once the player has it on, asks once whether a newer version is out, and takes the answer when it is
    /// there. Turned off on the way, the answer is left where it is.
    #[cfg(feature = "new-version")]
    fn look_for_new_version(&mut self) {
        let Some(look) = self.look.filter(|_| self.setting(NEW_VERSIONS) == b"on") else {
            return;
        };
        match self.looking.get_or_insert_with(|| look.start()).take() {
            Some(Ok(newest)) => {
                log!(Info, "the newest version is {newest}");
                let newer = notes::parse_version(&self.screen.version).is_some_and(|this| newest > this);
                self.screen.newer = newer.then_some(newest);
            }
            Some(Err(why)) => log!(Info, "whether a newer version is out isn't known: {why}"),
            None => {} // not yet, or it has been taken
        }
    }

    /// Lets the script do its part of the next frame. How it ends, when it does.
    fn follow_script(&mut self, capture: &mut Option<PathBuf>) -> Option<Result<(), String>> {
        let driver = self.driver.as_mut()?;
        let ready = can_sail(&self.launcher, &self.screen.settings, &self.screen.base, &mut self.host).is_ok();
        let turn = driver.turn(&mut self.screen, &self.launcher, ready);
        for line in driver.said.drain(..) {
            log!(Info, "script: {line}");
        }
        match turn {
            Turn::Draw => {}
            // SAFETY: this is ImGui's thread, between two frames.
            Turn::Tap(at) => unsafe { imgui::tap(at) },
            Turn::Press(key) => unsafe { imgui::press_key(key) },
            Turn::Capture(path) => *capture = Some(path),
            Turn::Finished => return Some(Ok(())),
            Turn::Failed(why) => return Some(Err(why)),
        }
        None
    }

    /// The window was left. Whether that is what the script was at.
    fn left(&mut self, leave: Leave) -> Result<(), String> {
        let Some(driver) = &mut self.driver else {
            return Ok(());
        };
        let result = if leave == Leave::Sail { driver.sailed() } else { driver.closed() };
        for line in driver.said.drain(..) {
            log!(Info, "script: {line}");
        }
        result
    }

    /// Shows the window until the player leaves it, or its script fails.
    fn show(&mut self, fonts: Fonts, scale: Scale) -> Result<Leave, String> {
        let _look = KeptLook::keep();
        // SAFETY: this is the thread aurora started ImGui on, as in the frames below.
        unsafe { apply_style(scale, self.launcher.config.handheld) };
        let mut touch = TouchFeed::start(scale);
        // The Controls deck reads and sets controller 1's keys (controls.h): the same keys the game gets.
        system::pad::start();
        let start = Instant::now();
        let mut last = start;
        let mut frames = 0;
        let mut capture = None;
        loop {
            if !system::update(|scancode| self.host.key_down(scancode)) {
                return self.left(Leave::Quit).map(|()| Leave::Quit);
            }
            self.host.poll();
            // While a control waits, and until its answer is let go, the keys and the controller don't move
            // round the launcher (an Enter given to a row would press it again).
            system::set_navigation(!crate::screen::Host::capturing(&mut self.host));
            self.host.take_picks(&self.launcher, &mut self.screen.settings);
            touch.feed(self.screen.touch_editor.is_some());
            self.read_mods();
            #[cfg(feature = "new-version")]
            self.look_for_new_version();
            self.screen.time = start.elapsed().as_secs_f64();
            if let Some(end) = self.follow_script(&mut capture) {
                return end.map(|()| Leave::Quit);
            }
            if !system::begin_frame() {
                std::thread::sleep(Duration::from_millis(10));
                continue;
            }
            // SAFETY: between begin_frame and end_frame aurora is in an ImGui frame.
            let ui = unsafe { Ui::in_frame() };
            let leave = self.screen.draw(&ui, fonts, scale, &mut self.launcher, &mut self.host);
            system::end_frame();
            if let Some(path) = capture.take() {
                system::capture(&from_path(&path)); // a failure says why itself
            }
            frames += 1;
            if frames == 30 {
                system::renderer_started();
            }
            if let Some(leave) = leave {
                return self.left(leave).map(|()| leave);
            }
            if let Some(rest) = FRAME.checked_sub(last.elapsed()) {
                std::thread::sleep(rest);
            }
            last = Instant::now();
        }
    }

    /// Keeps the choices and turns them into the flags the game gets.
    fn set_sail(&mut self, settings_path: &Path) -> Vec<Vec<u8>> {
        let Screen { settings, base, version, scripts_folder, mods, mods_changed, .. } = &mut self.screen;
        if notes::is_release(version) {
            settings.set(SEEN_VERSION, version.as_str());
        }
        if *mods_changed {
            if let Err(why) = mods::write(&to_path(scripts_folder), mods) {
                log!(Warning, "could not write {}/mods/load_order.txt: {why}", show(scripts_folder));
            }
        }
        save(settings, settings_path);
        // Which languages count depends on whether the disc is the European one: found out here too, for a
        // run that goes straight on without drawing the window.
        let given = self.launcher.find("disc").is_some_and(|disc| locked(disc, base));
        let disc = if given { base.value("--disc") } else { self.launcher.get(settings, "disc") };
        self.launcher.disc_european = !disc.is_empty() && self.host.is_disc(DiscId::European, disc);
        self.launcher.settings_args(settings, base)
    }
}

fn joined(args: &[Vec<u8>]) -> String {
    let quoted = args.iter().map(|arg| if arg.contains(&b' ') { format!("\"{}\"", show(arg)) } else { show(arg).into() });
    quoted.collect::<Vec<String>>().join(" ")
}

/// Runs the launcher.
fn run(args: impl IntoIterator<Item = Vec<u8>>) -> End {
    let Asked { base, window, play, record: record_to, script } = read_command_line(args);
    let driver = match script.map(|path| read_script(&path)).transpose() {
        Ok(driver) => driver,
        Err(why) => {
            log!(Error, "script: {why}");
            return End::Failed;
        }
    };
    let user_folder = system::user_folder();
    let settings_path = settings_path();
    let mut settings = Settings::default();
    let first_run = load(&mut settings, &settings_path).is_err();
    let from = if first_run { "no settings yet at" } else { "settings from" };
    log!(Info, "{from} {}", settings_path.display());

    let version = system::version();
    log!(Info, "Skies Eternal {version}");
    #[cfg(feature = "new-version")]
    let look = new_version::Look::for_run(&version, driver.is_some(), first_run);
    #[cfg(feature = "new-version")]
    let looks_out = look.is_some() || driver.is_some() || !new_version::under_game_launcher();
    let mut run = Run {
        launcher: Launcher::new(config()),
        host: GameHost::new(),
        screen: Screen {
            settings,
            base,
            version,
            #[cfg(feature = "new-version")]
            looks_out,
            whats_new: system::changelog(),
            // The game's touch controls read it (touch_controls.cpp).
            touch_layout_path: [&user_folder[..], b"touch_layout.txt"].concat(),
            ..Screen::default()
        },
        own_scripts: [&user_folder[..], b"scripts"].concat(),
        driver,
        #[cfg(feature = "new-version")]
        look,
        #[cfg(feature = "new-version")]
        looking: None,
    };
    // The first time a player who has sailed before opens a new release, the launcher opens on its notes
    // (docs/launcher.md, "What's new").
    let version = &run.screen.version;
    if !first_run && notes::is_release(version) && run.setting(SEEN_VERSION) != version.as_bytes() {
        run.screen.deck = Deck::News;
    }
    // Back from a scene: on the list it was chosen from, whatever the command line and the settings say
    // about showing the window.
    let from_scene = std::env::var_os(BACK_FROM_SCENE).is_some();
    if from_scene {
        run.screen.deck = Deck::Cutscenes;
        std::env::remove_var(BACK_FROM_SCENE);
    }
    run.screen.scenes = scenes::all();
    let cards = match run.screen.base.value("--card-dir") {
        b"" => to_path(&user_folder),
        given => to_path(given),
    };
    scenes::mark_reached(&mut run.screen.scenes, &cards.join("USA").join("Card A"));
    run.find_things();
    run.read_mods();
    let millis = SystemTime::now().duration_since(SystemTime::UNIX_EPOCH).map_or(0, |since| since.subsec_millis());
    run.screen.lookout = millis as usize % LOOKOUT_LINES.len();

    // A game launcher's controller view (RecompLauncher's Big Picture mode) plays full screen, unless the
    // command line chose (docs/launchers.md).
    let big_picture = std::env::var_os("RECOMPLAUNCHER_MODE").is_some_and(|mode| mode == "bigpicture");
    if !cfg!(target_os = "android") && big_picture && run.is_open("display") {
        run.screen.base.args.push("--fullscreen".into());
        log!(Info, "full screen: RECOMPLAUNCHER_MODE is bigpicture");
    }

    // Straight to the skies: the player turned the launcher off, didn't ask for it with --launcher or by
    // holding Shift or a controller's Select (in the Deck's Game Mode there is no Shift to hold), and the
    // disc still opens. --play (a game launcher's Play: docs/launchers.md) goes straight on whatever the
    // settings say about showing the launcher, and on the first run too, with the console's own settings;
    // Shift or Select still bring the window.
    system::update(|_| ());
    let hidden = !window && !first_run && run.setting(SHOW_EVERY_TIME) != b"on";
    let straight = (play || hidden)
        && run.driver.is_none()
        && !from_scene
        && !system::shift_held()
        && !system::select_held()
        && can_sail(&run.launcher, &run.screen.settings, &run.screen.base, &mut run.host).is_ok();
    if !straight {
        let Some(Drawn { fonts: Some(fonts), scale }) = drawn() else {
            log!(Error, "the launcher's typefaces did not load");
            return if run.driver.is_some() { End::Failed } else { End::Ashore };
        };
        run.screen.logo = load_logo();
        match run.show(fonts, scale) {
            Ok(Leave::Sail) => {}
            Ok(Leave::Quit) => {
                log!(Info, "stayed ashore");
                return End::Ashore;
            }
            Err(why) => {
                log!(Error, "script: {why}");
                return End::Failed;
            }
        }
    }

    let added = run.set_sail(&settings_path);
    log!(Info, "setting sail with: {}", joined(&added));
    if let Some(path) = record_to {
        record(&to_path(&path), &added);
    }
    let mut args = std::mem::take(&mut run.screen.base.args);
    if let Some(driver) = &mut run.driver {
        args.extend(driver.with.drain(..).map(Into::into));
        std::env::set_var(SCRIPT_DONE, driver.done().to_string());
    }
    args.push(in_game::MARKER.into());
    args.extend(added);
    if let Some(scene) = run.screen.scene {
        args.extend([b"--scene".to_vec(), scene.into()]); // for this run only, so never in the settings
    }
    End::Sail(args)
}

/// "1280x720".
fn size_in(text: &[u8]) -> Option<(i32, i32)> {
    let (width, height) = std::str::from_utf8(text).ok()?.split_once('x')?;
    Some((width.parse().ok()?, height.parse().ok()?))
}

/// The launcher's window is 16:9; the game's is 4:3 unless it is widescreen.
fn shape_window(args: &BaseArgs) {
    if args.has("--window-size") {
        if let Some((width, height)) = size_in(args.value("--window-size")) {
            system::set_window_size(width, height);
        }
    } else if !args.has("--widescreen") {
        let (_, height) = system::window_size();
        if height > 0 && !system::is_fullscreen() {
            system::set_window_size(height * 4 / 3, height);
        }
    }
    if args.has("--fullscreen") || args.has("--windowed") {
        system::set_fullscreen(args.has("--fullscreen"));
    }
}

/// A command line for C, which lives for the rest of the process (main and the soft reset keep pointers
/// into it).
///
/// # Safety
/// `program` is a string that lives as long, and both answers can be written.
unsafe fn give(program: *mut c_char, args: Vec<Vec<u8>>, out_argc: *mut c_int, out_argv: *mut *mut *mut c_char) {
    let strings = args.into_iter().filter_map(|arg| CString::new(arg).ok()).map(CString::into_raw);
    let mut list: Vec<*mut c_char> = std::iter::once(program).chain(strings).collect();
    *out_argc = list.len() as c_int;
    list.push(std::ptr::null_mut());
    *out_argv = list.leak().as_mut_ptr();
}

/// A command line's arguments, without the program's name.
///
/// # Safety
/// `argv` holds `argc` strings.
unsafe fn arguments(argc: c_int, argv: *const *const c_char) -> Vec<Vec<u8>> {
    (1..argc.max(1) as usize).map(|i| CStr::from_ptr(*argv.add(i)).to_bytes().to_vec()).collect()
}

/// The values of every `--flag value`.
fn values(args: &[Vec<u8>], flag: &str) -> Vec<Vec<u8>> {
    args.windows(2).filter(|pair| pair[0] == flag.as_bytes()).map(|pair| pair[1].clone()).collect()
}

// ---- What the game calls -----------------------------------------------------------------------------

/// # Safety
/// `argv` holds `argc` strings.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_wanted(argc: c_int, argv: *const *const c_char) -> c_int {
    c_int::from(wanted(&arguments(argc, argv)))
}

/// # Safety
/// This thread has ImGui's current context, and its atlas is not built yet.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_add_fonts(width: u32, height: u32, display_scale: f32) {
    // SDL's display scale is the pixels a point times what the system asks for on top: on a Retina Mac the
    // first alone (2 and 2), on Android the second alone (the window is in pixels, and a 7-inch 1080p
    // screen asks for about 2.6). The fonts are rasterized for the pixels; the launcher grows by what is
    // asked on top, to fill the screen (`Scale::for_window`).
    let display = if display_scale > 0.0 { display_scale } else { 1.0 };
    let density = system::pixel_density().unwrap_or(display);
    let mut scale = Scale::new(1.0);
    if width > 0 && height > 0 {
        // A Steam Deck asks for nothing on top (gamescope and KDE both say 1), but its 7-inch 1280x800
        // screen is held close: a handheld asks for at least 2, so the fit's cap decides, 1.33x there
        // (about the Odin 2's 2x at 1080p, held at the same distance).
        let least = if system::handheld() { 2.0 } else { 0.0 };
        scale = Scale::for_window(width as f32, height as f32, (display / density).max(least));
        log!(
            Info,
            "window {width}x{height}, display scale {display:.2}, pixel density {density:.2}: launcher at {:.2}x",
            scale.factor()
        );
    }
    let fonts = Fonts::add(&system::font_files(), scale, density);
    *DRAWN.lock().unwrap_or_else(PoisonError::into_inner) = Some(Drawn { fonts, scale });
}

/// # Safety
/// `argv` holds `argc` strings, the first the program's name; aurora has started, on this thread.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_run(
    argc: c_int,
    argv: *const *mut c_char,
    out_argc: *mut c_int,
    out_argv: *mut *mut *mut c_char,
) -> c_int {
    let args = match run(arguments(argc, argv.cast())) {
        End::Sail(args) => args,
        End::Ashore => return 0,
        End::Failed => return -1,
    };
    let args = BaseArgs { args };
    shape_window(&args);
    give(*argv, args.args, out_argc, out_argv);
    1
}

/// # Safety
/// `skies_launcher_run` has returned 1, on this thread, and no frame is open.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_progress(done: f32) -> c_int {
    let Some(Drawn { fonts: Some(fonts), scale }) = drawn() else {
        return 1;
    };
    let mut preparing = PREPARING.lock().unwrap_or_else(PoisonError::into_inner);
    let preparing = preparing.get_or_insert_with(|| {
        let mut settings = Settings::default();
        let _ = load(&mut settings, &settings_path()); // none: the system's sky
        Preparing { start: Instant::now(), night: chosen_night(&settings, system::dark), last: None }
    });
    if preparing.last.is_some_and(|last| last.elapsed() < PREPARING_FRAME) {
        return 1;
    }
    if !system::update(|_| ()) {
        return 0;
    }
    if system::begin_frame() {
        draw_preparing(&Ui::in_frame(), fonts, scale, preparing.start.elapsed().as_secs_f64(), done, preparing.night);
        system::end_frame();
    }
    preparing.last = Some(Instant::now());
    1
}

/// # Safety
/// `id` is a string, and the last answer is no longer used.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_saved_setting(id: *const c_char) -> *const c_char {
    static ANSWER: Mutex<Option<CString>> = Mutex::new(None);
    let mut settings = Settings::default();
    let _ = load(&mut settings, &settings_path()); // none saved yet: the initial ones
    let launcher = Launcher::new(config());
    let value = launcher.get(&settings, &CStr::from_ptr(id).to_string_lossy());
    let mut answer = ANSWER.lock().unwrap_or_else(PoisonError::into_inner);
    answer.insert(CString::new(value).unwrap_or_default()).as_ptr()
}

/// # Safety
/// Both are strings.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_save_setting(id: *const c_char, value: *const c_char) {
    save_setting(&CStr::from_ptr(id).to_string_lossy(), CStr::from_ptr(value).to_bytes());
}

#[no_mangle]
pub extern "C" fn skies_launcher_font(heading: c_int) -> *mut c_void {
    let fonts = drawn().and_then(|drawn| drawn.fonts);
    let font = fonts.map(|fonts| if heading != 0 { fonts.heading } else { fonts.body });
    font.map_or(std::ptr::null_mut(), Font::as_ptr)
}

/// # Safety
/// `argv` holds `argc` strings, the first the program's name; `now` is one; this is ImGui's thread.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_options_open(
    argc: c_int,
    argv: *const *mut c_char,
    now: *const c_char,
    out_argc: *mut c_int,
    out_argv: *mut *mut *mut c_char,
) -> c_int {
    let Some(args) = in_game::open(arguments(argc, argv.cast()), CStr::from_ptr(now).to_bytes()) else {
        return 0;
    };
    give(*argv, args, out_argc, out_argv);
    1
}

#[no_mangle]
pub extern "C" fn skies_launcher_options_feed() {
    in_game::feed();
}

#[no_mangle]
pub extern "C" fn skies_launcher_options_key(scancode: c_int) {
    in_game::key_down(scancode);
}

#[no_mangle]
pub extern "C" fn skies_launcher_options_draw() -> c_int {
    c_int::from(in_game::draw())
}

/// # Safety
/// `program` is a string that lives as long as the program.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_options_changed(
    program: *mut c_char,
    out_argc: *mut c_int,
    out_argv: *mut *mut *mut c_char,
) -> c_int {
    let Some(args) = in_game::changed() else {
        return 0;
    };
    give(program, args, out_argc, out_argv);
    1
}

/// # Safety
/// `choice` is a string.
#[no_mangle]
pub unsafe extern "C" fn skies_launcher_options_choose(choice: *const c_char) {
    in_game::choose(CStr::from_ptr(choice).to_bytes());
}

#[no_mangle]
pub extern "C" fn skies_launcher_options_close() {
    in_game::close();
}

/// # Safety
/// `folder` is a string and `argv` holds `argc` of them.
#[no_mangle]
pub unsafe extern "C" fn skies_import_dreamcast_music(
    folder: *const c_char,
    argc: c_int,
    argv: *const *const c_char,
) -> c_int {
    let discs = values(&arguments(argc, argv), "--dreamcast-disc");
    c_int::from(dreamcast::music_from_command_line(CStr::from_ptr(folder).to_bytes().into(), discs))
}

/// # Safety
/// `folder` is a string and `argv` holds `argc` of them.
#[no_mangle]
pub unsafe extern "C" fn skies_import_dreamcast_textures(
    folder: *const c_char,
    argc: c_int,
    argv: *const *const c_char,
) -> c_int {
    let args = arguments(argc, argv);
    let gamecube = values(&args, "--disc").pop().unwrap_or_default();
    let discs = values(&args, "--dreamcast-disc");
    c_int::from(dreamcast::textures_from_command_line(CStr::from_ptr(folder).to_bytes(), &gamecube, &discs))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn args(line: &str) -> Vec<Vec<u8>> {
        line.split_whitespace().map(Into::into).collect()
    }

    #[test]
    fn when_the_launcher_opens() {
        for (line, opens) in [
            ("", true),
            ("--fast", true),
            ("--disc a.iso", false),
            ("--disc=a.iso", false),
            ("--disc a.iso --launcher", true),
            ("--play --disc a.iso", true),
            ("--background --launcher", false),
            ("--discs a.iso", true),
            ("--background --disc a.iso --launcher-script a.txt", true),
        ] {
            assert_eq!(wanted(&args(line)), opens, "{line}");
        }
    }

    #[test]
    fn the_launchers_own_flags_are_not_the_games() {
        let asked = read_command_line(args("--launcher --fast --launcher-record a.txt --play --launcher-record"));
        assert_eq!(asked.base.args, args("--fast --launcher-record"));
        assert_eq!(asked.record.as_deref(), Some(&b"a.txt"[..]));
        assert!(asked.window && asked.play);
        let scripted = read_command_line(args("--disc a.iso --launcher-script a.txt"));
        assert_eq!(scripted.base.args, args("--disc a.iso"));
        assert_eq!(scripted.script.as_deref(), Some(&b"a.txt"[..]));
        let again = read_command_line(args("--mute --launcher-options --disc a.iso"));
        assert_eq!(again.base.args, args("--mute"));
    }

    #[test]
    fn a_picture_shrinks_without_dark_edges() {
        let clear = [0, 0, 0, 0];
        let red = [200, 10, 0, 255];
        let from = Picture { width: 2, height: 2, rgba: [red, clear, clear, red].concat() };
        assert_eq!(shrink(&from, 2).rgba, [200, 10, 0, 127]);
        assert_eq!(shrink(&from, 1).rgba, from.rgba);
    }

    #[test]
    fn a_window_size_is_read() {
        assert_eq!(size_in(b"1280x720"), Some((1280, 720)));
        assert_eq!(size_in(b"1280"), None);
    }

    #[test]
    fn flags_are_recorded_on_the_first_line() {
        let path = std::env::temp_dir().join(format!("skies-record-{}", std::process::id()));
        std::fs::write(&path, "--fast\nmore\n").unwrap();
        record(&path, &args("--disc a.iso"));
        assert_eq!(std::fs::read(&path).unwrap(), b"--fast --disc a.iso\n");
        std::fs::remove_file(&path).unwrap();
    }
}
