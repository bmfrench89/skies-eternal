//! Draws the launcher without a window or a GPU, with stand-ins for the discs, the imports and the
//! controller. tools/launcher/preview.py builds and runs it, linking ImGui and
//! tools/launcher/preview_frame.cpp; see docs/launcher.md.
//!
//!     preview <out.rgba> <width> <height> <scale> <assets> <logo.rgba> <logo w> <logo h>
//!             [--deck N] [--time T] [--settings FILE] [--base "ARGS"] [--hover X,Y [--wheel N]]
//!             [--mods a,b,_c] [--scenes 1,0,...] [--ui S] [--import STATE] [--texture-import STATE]
//!             [--disc-import STATE] [--version V] [--whats-new FILE] [--handheld 0|1]
//!             [--android 0|1] [--controls pad|none|listen|own] [--sky day|night]
//!             [--preparing DONE] [--newer V] [--touch-edit gamecube|diamond] [--touch-select N] [--script FILE --frames N] [--launcher-script FILE --frames N]
//!
//! `--import` shows the Dreamcast music import as it stands: none (no discs found), found,
//! DONE/TOTAL (running), done, failed, or missing (no importer); `--texture-import` the Dreamcast
//! textures' and `--disc-import` the Japanese disc's the same way.
//!
//! `--preparing` draws the screen of the first Set Sail instead, with that much done (0 to 1).
//!
//! `--launcher-script` does a launcher script's lines (docs/launcher.md, "A script") for up to that many
//! frames, printing them as the log has them; a Watch or Set Sail comes straight back, as after a scene.
//!
//! `--script` plays what a player does (preview_frame.h) over that many frames from the start, with
//! the imports and the Controls deck answering, and prints a line a frame: the number of what was
//! drawn, where the launcher stands and what it asked for. `<out.rgba>` may then be -, for no
//! picture. Otherwise it writes width*scale x height*scale RGBA pixels.

use skies_launcher::imgui::{TouchEditor, Ui};
use skies_launcher::mods::Mod;
use skies_launcher::screen::{
    apply_style, can_sail, chosen_night, draw_preparing, ControlRow, ControlsView, DiscImport, Driver, FontFiles, Fonts, Host, Import, Leave, Listening, Logo, Phase,
    Scale, Screen, Status, Turn, OLD_OPENING_HINT,
};
use skies_launcher::{imgui, scenes, script, Config, Deck, Language, Launcher, Opt, Platform, Settings};
use std::ffi::{c_char, CString};
use std::io::Write;
use std::path::Path;

// tools/launcher/preview_frame.h.
extern "C" {
    fn preview_open(width: i32, height: i32, scale: f32);
    fn preview_textures(logo: *const c_char, logo_width: i32, logo_height: i32);
    fn preview_script(path: *const c_char);
    fn preview_begin(frame: i32, x: f32, y: f32, wheel: f32);
    fn preview_end() -> u64;
    fn preview_write(path: *const c_char);
}

struct PreviewHost {
    disc: Vec<u8>,
    /// By `Import`.
    imports: [DiscImport; 4],
    /// `--controls`: "none" for no controller, "own" for keys of the player's own.
    controls: String,
    /// The keyboard layout the keys are.
    keys: Option<usize>,
    listening: Option<Listening>,
    queued: u32,
    /// The soundtrack's folder is from before 1.4.2.
    old_import: bool,
    /// What the screen has asked for since the last line.
    asked: String,
}

fn text(bytes: &[u8]) -> std::borrow::Cow<'_, str> {
    String::from_utf8_lossy(bytes)
}

fn is_europe(path: &[u8]) -> bool {
    text(path).contains("(Europe)")
}

impl PreviewHost {
    fn import(&mut self, what: Import) -> &mut DiscImport {
        &mut self.imports[what as usize]
    }

    /// With a script, an import runs for 100 frames and is done.
    fn step(&mut self) {
        for import in self.imports.iter_mut().filter(|import| import.phase == Phase::Running) {
            import.done += import.total / 100;
            import.seconds += 3.0;
            if import.done >= import.total {
                import.phase = Phase::Done;
                import.message = "All aboard.".into();
            }
        }
    }
}

impl Host for PreviewHost {
    fn disc_european(&mut self) -> bool {
        is_europe(&self.disc)
    }

    fn pick(&mut self, option: &Opt) {
        self.asked += &format!(" pick:{}", option.id);
    }

    fn open_folder(&mut self, path: &[u8]) {
        self.asked += &format!(" folder:{}", text(path));
    }

    fn open_url(&mut self, url: &[u8]) {
        self.asked += &format!(" url:{}", text(url));
    }

    fn share_log(&mut self) {
        self.asked += " share-log";
    }

    fn status(&mut self, option: &Opt, settings: &Settings) -> Option<Status> {
        let value = settings.values.get(option.id.as_bytes()).filter(|value| !value.is_empty());
        let words = match (option.id, value) {
            ("disc", Some(path)) if is_europe(path) => "Aboard: Skies of Arcadia Legends (Europe), GEAP8P.",
            ("disc", Some(_)) => "Aboard: Skies of Arcadia Legends (USA), GEAE8P.",
            ("eu_disc", Some(_)) => "Aboard: the European disc opens.",
            ("jp_disc", Some(_)) => "Aboard: the Japanese disc opens.",
            ("font", Some(_)) if settings.values.get(b"font.use".as_slice()).is_none_or(|on| on != b"off") => {
                "Found in Dolphin's GC folder."
            }
            ("font", _) => "Using the built-in font, a free look-alike from Dolphin. Nothing to do here.",
            _ => return None,
        };
        Some(Status { text: words.into(), good: true })
    }

    fn hint(&mut self, option: &Opt, settings: &Settings) -> Option<String> {
        let value = |id: &str| settings.values.get(id.as_bytes()).map_or(&[][..], |value| value);
        let old = self.old_import
            && option.id == "dreamcast_music"
            && !value("dreamcast_music").is_empty()
            && value("gamecube_intro_music") != b"on";
        old.then(|| OLD_OPENING_HINT.into())
    }

    /// As the game says it (src/features/options/options.c).
    fn waits_for_start(&mut self, option: &Opt) -> bool {
        matches!(option.id, "renderer" | "title_logo" | "voices")
    }

    fn shaders_queued(&mut self) -> u32 {
        self.queued
    }

    fn import_state(&mut self, what: Import) -> DiscImport {
        self.import(what).clone()
    }

    fn start_import(&mut self, what: Import, choose: bool) {
        self.asked += &format!(" import:{}{}", what as usize, if choose { ":choose" } else { "" });
        let import = self.import(what);
        import.phase = Phase::Running;
        import.done = 0;
        import.total = if matches!(what, Import::Music | Import::Textures) { 112 } else { 1000 };
        import.seconds = 0.0;
        import.song = "m0101_0".into();
    }

    fn cancel_import(&mut self, what: Import) {
        self.asked += &format!(" cancel:{}", what as usize);
        let import = self.import(what);
        import.phase = Phase::Idle;
        import.message = "Cancelled.".into();
    }

    fn controls(&mut self) -> ControlsView {
        const DOLPHIN: [&str; 20] = [
            "X", "Z", "C", "S", "D", "Enter", "Q", "W", "Up arrow", "Down arrow", "Left arrow", "Right arrow", "T",
            "G", "F", "H", "I", "K", "J", "L",
        ];
        const XBOX: [&str; 20] = [
            "A", "B", "X", "Y", "Right shoulder", "Start", "Left trigger", "Right trigger", "Left stick", "Left stick",
            "Left stick", "Left stick", "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Right stick",
            "Right stick", "Right stick", "Right stick",
        ];
        let connected = self.controls != "none";
        let rows = (0..20).map(|control| {
            // Not the triggers nor the sticks.
            let takes_button = control < 6 || (12..16).contains(&control);
            let key = if self.controls == "own" && control == 0 { "Space" } else { DOLPHIN[control] };
            ControlRow {
                key: key.into(),
                button: if takes_button && !connected { "" } else { XBOX[control] }.into(),
                button_settable: takes_button && connected,
            }
        });
        ControlsView {
            rows: rows.collect(),
            layout: self.keys,
            controller: if connected { "Xbox Series X Controller" } else { "" }.into(),
            listening: self.listening,
        }
    }

    fn listen(&mut self, to: Listening) {
        self.asked += &format!(" listen:{}{}", to.row, if to.button { ":button" } else { "" });
        self.listening = Some(to);
    }

    fn stop_listening(&mut self) {
        self.asked += " stop";
        self.listening = None;
    }

    fn capturing(&mut self) -> bool {
        self.listening.is_some()
    }

    fn use_layout(&mut self, layout: usize) {
        self.asked += &format!(" layout:{layout}");
        self.keys = Some(layout);
    }

    fn reset_controller(&mut self) {
        self.asked += " reset";
    }
}

/// `--import`'s states, with what a player would see in them.
fn set_import(import: &mut DiscImport, state: &str) {
    import.available = state != "missing";
    if let Some((done, total)) = state.split_once('/') {
        import.phase = Phase::Running;
        import.done = done.parse().unwrap();
        import.total = total.parse().unwrap();
        import.song = "m0367_0".into();
        import.seconds = 30.0 * f64::from(import.done);
    } else if matches!(state, "found" | "done" | "failed") {
        import.discs = vec![
            b"/Users/captain/Games/Dreamcast/Skies of Arcadia (USA) (Disc 1).chd".into(),
            b"/Users/captain/Games/Dreamcast/Skies of Arcadia (USA) (Disc 2).chd".into(),
        ];
        if state == "done" {
            import.phase = Phase::Done;
            import.message = "The Dreamcast soundtrack is aboard: 105 songs from your discs.".into();
        } else if state == "failed" {
            import.phase = Phase::Failed;
            import.message = "no Skies of Arcadia sound driver on this disc (BONITO.DRV and ARESNEW.MLT): is it the \
                              Dreamcast Skies of Arcadia?"
                .into();
        }
    }
}

/// A file's bytes, kept until the program ends.
fn kept_file(path: &Path) -> &'static [u8] {
    Vec::leak(std::fs::read(path).unwrap())
}

fn c_path(path: &str) -> CString {
    CString::new(path).unwrap()
}

/// One frame, drawn: its number, and how the player left, if they did.
fn frame(
    number: i32,
    mouse: (f32, f32, f32),
    screen: &mut Screen,
    (fonts, scale): (Fonts, Scale),
    launcher: &mut Launcher,
    host: &mut PreviewHost,
) -> (u64, Option<Leave>) {
    let (x, y, wheel) = mouse;
    // SAFETY: the context is this thread's, from preview_open; the frame is open for `ui`'s life.
    unsafe {
        preview_begin(number, x, y, wheel);
        let leave = screen.draw(&Ui::in_frame(), fonts, scale, launcher, host);
        (preview_end(), leave)
    }
}

/// Does a launcher script's lines, as src/launcher/src/host/entry.rs has the game do them.
fn follow(
    lines: Vec<script::Line>,
    frames: i32,
    screen: &mut Screen,
    drawn: (Fonts, Scale),
    launcher: &mut Launcher,
    host: &mut PreviewHost,
) {
    let mut driver = Driver::new(lines.clone(), 0);
    let mut opened = 0;
    for number in 0..frames {
        screen.time = f64::from(number - opened) / 60.0;
        let ready = can_sail(launcher, &screen.settings, &screen.base, host).is_ok();
        let turn = driver.turn(screen, launcher, ready);
        let mut result = Ok(());
        match turn {
            Turn::Draw => {}
            // SAFETY: the context is this thread's, and no frame is open.
            Turn::Tap(at) => unsafe { imgui::tap(at) },
            Turn::Press(key) => unsafe { imgui::press_key(key) },
            Turn::Capture(path) => println!("{number} capture {}", path.display()),
            Turn::Finished => return,
            Turn::Failed(why) => result = Err(why),
        }
        let (_, leave) = frame(number, (-1.0, 0.0, 0.0), screen, drawn, launcher, host);
        match leave {
            Some(Leave::Sail) => {
                result = driver.sailed();
                println!("{number} sail {} {:?}", screen.scene.unwrap_or("-"), driver.with);
                // The game starts, ends and opens the launcher again, on the list if it was a scene.
                driver = Driver::new(lines.clone(), driver.done());
                (screen.deck, opened) = (if screen.scene.is_some() { Deck::Cutscenes } else { Deck::Setup }, number);
                (screen.scene, screen.sail_time) = (None, None);
            }
            Some(Leave::Quit) => {
                result = driver.closed();
                println!("{number} quit");
            }
            None => {}
        }
        for line in driver.said.drain(..) {
            println!("{number} {line}");
        }
        if let Err(why) = result {
            println!("{number} failed: {why}");
            std::process::exit(1);
        }
        if leave == Some(Leave::Quit) {
            return;
        }
    }
    println!("{frames} failed: out of frames");
    std::process::exit(1);
}

fn main() {
    let args: Vec<String> = std::env::args().collect();
    if args.len() < 9 {
        eprintln!("usage: see the comment at the top of src/launcher/examples/preview.rs");
        std::process::exit(2);
    }
    let density: f32 = args[4].parse().unwrap();
    let (logo_width, logo_height): (i32, i32) = (args[7].parse().unwrap(), args[8].parse().unwrap());
    let mut config = Config { platform: Platform::HERE, android: false, handheld: false };
    let mut screen = Screen::default();
    screen.scenes = scenes::all();
    let mut host = PreviewHost {
        disc: Vec::new(),
        imports: Default::default(),
        controls: "pad".into(),
        keys: Some(0),
        listening: None,
        queued: 0,
        old_import: false,
        asked: String::new(),
    };
    let mut scale = Scale::new(1.0);
    let mut time = 4.0;
    let mut hover = (-1.0, -1.0);
    let mut wheel = 0.0;
    let mut touch_select = None;
    let mut languages: Vec<Language> = Vec::new();
    let (mut script, mut frames) = (String::new(), 0);
    let mut lines = None;
    let mut sailing = None;
    let mut preparing = None;
    for pair in args[9..].chunks_exact(2) {
        let value = pair[1].as_str();
        let number = || value.parse::<f64>().unwrap();
        match pair[0].as_str() {
            "--handheld" => config.handheld = value != "0",
            "--android" => config.android = value != "0",
            "--deck" => screen.deck = Deck::ALL[number() as usize],
            "--in-game" => screen.in_game = value != "0",
            "--time" => time = number(),
            "--settings" => screen.settings.load(Path::new(value)).unwrap(),
            "--base" => screen.base.args.extend(value.split_whitespace().map(|word| word.as_bytes().to_vec())),
            "--hover" => {
                let (x, y) = value.split_once(',').unwrap();
                hover = (x.parse().unwrap(), y.parse().unwrap());
            }
            "--wheel" => wheel = number() as f32,
            "--mods" => screen.mods.extend(value.split(',').map(|name| Mod {
                name: name.strip_prefix('_').unwrap_or(name).into(),
                enabled: !name.starts_with('_'),
                ..Mod::default()
            })),
            "--scenes" => {
                for (scene, reached) in screen.scenes.iter_mut().zip(value.split(',')) {
                    scene.reached = reached != "0";
                }
            }
            "--shaders" => host.queued = number() as u32,
            "--sail" => sailing = Some(number()),
            "--preparing" => preparing = Some(number() as f32),
            "--ui" => scale = Scale::new(number() as f32),
            "--import" => set_import(host.import(Import::Music), value),
            "--old-import" => host.old_import = value != "0",
            "--texture-import" => {
                let import = host.import(Import::Textures);
                set_import(import, value);
                import.song = "Reading the Dreamcast discs".into();
                if value == "done" {
                    import.message = "The Dreamcast's textures are aboard: 30 originals and 3998 in full size, from \
                                      your discs."
                        .into();
                }
            }
            "--disc-import" => {
                let import = host.import(Import::Japanese);
                set_import(import, value);
                import.available = value == "found";
                if value == "done" {
                    import.message = "Imported and checked: 2312 files, 321 MB. The game no longer reads the original \
                                      image, so you can move it off this device. Keep a copy: a later version may \
                                      need to import again."
                        .into();
                }
                host.import(Import::European).available = true;
            }
            "--sky" => screen.settings.set("launcher.sky", value),
            "--night" => screen.night = Some(number() as f32),
            "--controls" => {
                host.controls = value.into();
                host.keys = (value != "own").then_some(0);
                host.listening = (value == "listen").then_some(Listening { row: 1, button: false });
            }
            "--touch-edit" => {
                screen.settings.set("touch_style", value);
                screen.touch_editor = Some(TouchEditor::open(b"", value.as_bytes()));
            }
            "--touch-select" => touch_select = Some(number() as i32),
            "--script" => script = value.into(),
            "--launcher-script" => lines = Some(script::read(&std::fs::read_to_string(value).unwrap()).unwrap()),
            "--frames" => frames = number() as i32,
            "--languages" => {
                languages = value
                    .split('/')
                    .filter_map(|language| language.split_once('='))
                    .map(|(code, name)| Language { code: code.into(), name: name.into() })
                    .collect();
            }
            "--newer" => screen.newer = skies_launcher::notes::parse_version(value),
            "--version" => screen.version = value.into(),
            "--whats-new" => screen.whats_new = std::fs::read_to_string(value).unwrap(),
            flag => panic!("no such flag: {flag}"),
        }
    }
    if let (Some(editor), Some(control)) = (&mut screen.touch_editor, touch_select) {
        editor.select(control);
    }
    screen.sail_time = sailing.map(|since| time - since);
    screen.scripts_folder = b"~/Library/Application Support/Skies Eternal/scripts".into();
    host.disc = screen.settings.values.get(b"disc".as_slice()).cloned().unwrap_or_default();
    let mut launcher = Launcher::new(config);
    launcher.set_languages(&languages);

    let assets = Path::new(&args[5]);
    let files = FontFiles {
        fredoka_medium: kept_file(&assets.join("Fredoka-Medium.ttf")),
        fredoka_semibold: kept_file(&assets.join("Fredoka-SemiBold.ttf")),
        letters: kept_file(&assets.join("MPLUSRounded1c-Medium-letters.ttf")),
        fell: kept_file(&assets.join("IMFellEnglishSC-Regular.ttf")),
    };
    // SAFETY: preview_open makes this thread's context; the atlas is built by preview_textures.
    let fonts = unsafe {
        preview_open(args[2].parse().unwrap(), args[3].parse().unwrap(), density);
        let fonts = Fonts::add(&files, scale, density).expect("the launcher's fonts");
        preview_textures(c_path(&args[6]).as_ptr(), logo_width, logo_height);
        apply_style(scale, config.handheld);
        fonts
    };
    if screen.in_game {
        screen.focus_decks();
    } else {
        screen.logo = Some(Logo { texture: 2, width: logo_width as f32, height: logo_height as f32 });
    }

    if let Some(done) = preparing {
        let night = chosen_night(&screen.settings, || false);
        // SAFETY: as in `frame`.
        unsafe {
            preview_begin(0, -1.0, 0.0, 0.0);
            draw_preparing(&Ui::in_frame(), fonts, scale, time, done, night);
            preview_end();
        }
    } else if let Some(lines) = lines {
        follow(lines, frames, &mut screen, (fonts, scale), &mut launcher, &mut host);
    } else if script.is_empty() {
        // Settle the layout and the switches' slide over a second of frames, ending at `time`.
        screen.focus_sail = false;
        for number in 0..=60 {
            screen.time = time - f64::from(60 - number) / 60.0;
            // The wheel, spread over ten frames.
            let turned = if hover.0 >= 0.0 && (2..12).contains(&number) { -wheel / 10.0 } else { 0.0 };
            let mouse = (hover.0, hover.1, turned);
            frame(number, mouse, &mut screen, (fonts, scale), &mut launcher, &mut host);
        }
    } else {
        unsafe { preview_script(c_path(&script).as_ptr()) };
        let mut out = std::io::BufWriter::new(std::io::stdout().lock());
        for number in 0..frames {
            screen.time = f64::from(number) / 60.0;
            let (drawn, leave) =
                frame(number, (-1.0, 0.0, 0.0), &mut screen, (fonts, scale), &mut launcher, &mut host);
            write!(out, "{number} {drawn:016x} deck:{}", screen.deck as i32).unwrap();
            if screen.sail_time.is_some() {
                write!(out, " sailing").unwrap();
            }
            if screen.touch_editor.is_some() {
                write!(out, " arranging").unwrap();
            }
            match leave {
                Some(Leave::Sail) => {
                    write!(out, " sail").unwrap();
                    screen.sail_time = None;
                }
                Some(Leave::Quit) => write!(out, " quit").unwrap(),
                None => {}
            }
            for wanted in &screen.mods {
                write!(out, " {}{}", if wanted.enabled { "+" } else { "-" }, text(&wanted.name)).unwrap();
            }
            write!(out, "{} |", std::mem::take(&mut host.asked)).unwrap();
            for arg in launcher.settings_args(&screen.settings, &screen.base) {
                write!(out, " {}", text(&arg)).unwrap();
            }
            writeln!(out).unwrap();
            host.step();
        }
    }
    if script.is_empty() || args[1] != "-" {
        // SAFETY: the last frame is closed and its drawing still ImGui's.
        unsafe { preview_write(c_path(&args[1]).as_ptr()) };
    }
}
