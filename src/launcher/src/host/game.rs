//! What the screen asks of the program running it (`Host`), in the game: the file dialogs, whether
//! a file will do, the imports and the controller.

use super::job::Job;
use super::system::{self, activity, log, pad, show, Dialog, DiscId};
use super::{bindings, dreamcast, entry, finding, second_disc};
use crate::controls::CONTROL_LABELS;
use crate::options::{Kind, Opt};
use crate::paths::to_path;
use crate::rules::Launcher;
use crate::screen::{ControlRow, ControlsView, DiscImport, Host, Import, Listening, Status, OLD_OPENING_HINT};
use crate::settings::Settings;
use finding::is_document;
use std::collections::BTreeMap;
use std::sync::{Arc, Mutex, PoisonError};
use std::time::{Duration, Instant, SystemTime};

const ANDROID: bool = cfg!(target_os = "android");

/// The font row's line when no font is chosen (or it is switched off).
const BUILT_IN_FONT: &str = "Using the built-in font, a free look-alike from Dolphin. Nothing to do here.";

/// How long a control waits for its key or button.
const LISTEN_FOR: Duration = Duration::from_secs(6);
/// How often the Dreamcast discs are looked for again, so ones copied in while the launcher is open
/// show up.
const LOOK_AGAIN: Duration = Duration::from_secs(3);

/// What a dialog's answer is for.
#[derive(Clone, Debug)]
enum PickFor {
    /// A path option, by its id.
    Option(&'static str),
    /// The Dreamcast discs to import from.
    Import(Import),
}

#[derive(Debug)]
struct Pick {
    to: PickFor,
    /// At least one; only the imports take more.
    paths: Vec<Vec<u8>>,
}

/// A control waiting for its key or button.
struct Waiting {
    to: Listening,
    since: Instant,
    /// The button that chose the row has been let go.
    released: bool,
}

/// The Dreamcast soundtrack's folder as last checked for an opening song at the Dreamcast's own
/// tempo: its path, its manifest's time then, and the answer.
type Opening = (Vec<u8>, SystemTime, bool);

pub struct GameHost {
    /// The dialogs' answers, which may come on another thread, until `take_picks`.
    picks: Arc<Mutex<Vec<Pick>>>,

    music: Job,
    textures: Job,
    european: Job,
    japanese: Job,
    dcaudio: bool,

    /// Rows as of the last `take_picks`: the game's disc, and the European and Japanese ones.
    disc: Vec<u8>,
    eu_disc: Vec<u8>,
    jp_disc: Vec<u8>,
    /// The game's disc by its path, whose folder may hold the Dreamcast's. For a document picked on
    /// Android, the document and the path it has.
    disc_path: (Vec<u8>, Vec<u8>),

    /// The Dreamcast discs found, and when.
    dreamcast_discs: Vec<Vec<u8>>,
    dreamcast_looked: Option<Instant>,

    // What has been found out about files, once each.
    opens_as_disc: BTreeMap<Vec<u8>, bool>,
    is_disc: BTreeMap<(DiscId, Vec<u8>), bool>,
    is_chinese: BTreeMap<Vec<u8>, bool>,
    import_versions: BTreeMap<Vec<u8>, i32>,
    is_font: BTreeMap<Vec<u8>, bool>,
    document_names: BTreeMap<Vec<u8>, Option<Vec<u8>>>,
    opening: Option<Opening>,

    /// What an option's row says until its next pick, by the option's id.
    notes: BTreeMap<&'static str, &'static str>,
    /// The font the launcher found by itself, and what its row says.
    pub found_font: Option<(Vec<u8>, &'static str)>,

    /// Android: the folder option the system's folder picker is open for.
    folder_pending: Option<&'static str>,
    /// Android: what waits on All files access, and is asked for again once it is on.
    waits_for_access: Option<PickFor>,

    waiting: Option<Waiting>,
    /// A control's answer is still held: the launcher's keys wait.
    settling: bool,

    /// The options are open over the game, which runs with a language its disc allowed or without one.
    pub in_game: Option<bool>,
}

fn status(good: bool, text: impl Into<String>) -> Option<Status> {
    Some(Status { text: text.into(), good })
}

/// In the port's own folder, under the name an Android player would copy it to.
fn own_folder(name: &str) -> Vec<u8> {
    [&system::user_folder(), name.as_bytes()].concat()
}

impl GameHost {
    pub fn new() -> GameHost {
        GameHost {
            picks: Arc::default(),
            music: Job::default(),
            textures: Job::default(),
            european: Job::default(),
            japanese: Job::default(),
            dcaudio: dreamcast::program().is_some(),
            disc: Vec::new(),
            eu_disc: Vec::new(),
            jp_disc: Vec::new(),
            disc_path: Default::default(),
            dreamcast_discs: Vec::new(),
            dreamcast_looked: None,
            opens_as_disc: BTreeMap::new(),
            is_disc: BTreeMap::new(),
            is_chinese: BTreeMap::new(),
            import_versions: BTreeMap::new(),
            is_font: BTreeMap::new(),
            document_names: BTreeMap::new(),
            opening: None,
            notes: BTreeMap::new(),
            found_font: None,
            folder_pending: None,
            waits_for_access: None,
            waiting: None,
            settling: false,
            in_game: None,
        }
    }

    /// Whether the image at `path` is that disc, checked once a path.
    pub fn is_disc(&mut self, id: DiscId, path: &[u8]) -> bool {
        let check = || finding::readable(path) && system::is_disc(id, path);
        *self.is_disc.entry((id, path.into())).or_insert_with(check)
    }

    /// Whether that Japanese disc is its fan translation into Chinese, checked once a path.
    fn is_chinese(&mut self, path: &[u8]) -> bool {
        *self.is_chinese.entry(path.into()).or_insert_with(|| system::is_chinese_disc(path))
    }

    fn import_version(&mut self, path: &[u8]) -> i32 {
        *self.import_versions.entry(path.into()).or_insert_with(|| system::disc_import_version(path))
    }

    fn job(&mut self, what: Import) -> &mut Job {
        match what {
            Import::Music => &mut self.music,
            Import::Textures => &mut self.textures,
            Import::European => &mut self.european,
            Import::Japanese => &mut self.japanese,
        }
    }

    // ---- The dialogs --------------------------------------------------------------------------------

    fn show_dialog(&self, dialog: Dialog, to: PickFor) {
        let picks = self.picks.clone();
        system::show_dialog(dialog, move |paths| {
            picks.lock().unwrap_or_else(PoisonError::into_inner).push(Pick { to, paths });
        });
    }

    fn pick_option(&mut self, id: &'static str, kind: Kind) {
        self.notes.remove(id);
        // Android's disc and font are read through their content:// addresses; the rest by path
        // (docs/android.md, "Folders, saves and Dreamcast discs"), which needs All files access first.
        // Android's settings page for it opens; the picker follows when the player is back with it on
        // (`take_picks`).
        if ANDROID && !reads_documents(id) {
            if !activity::all_files_access() {
                self.waits_for_access = Some(PickFor::Option(id));
                self.notes.insert(id, "Turn on All files access for Skies Eternal, then come back: the picker opens.");
                activity::ask_all_files_access();
                return;
            }
            if kind == Kind::Folder {
                self.folder_pending = activity::pick_folder().then_some(id);
                return;
            }
        }
        let dialog = match id {
            _ if kind == Kind::Folder => Dialog::Folder,
            "disc" => Dialog::Disc,
            "eu_disc" | "jp_disc" => Dialog::SecondDisc,
            "font" => Dialog::Font,
            "import_card" => Dialog::MemoryCard,
            _ => Dialog::AnyFile,
        };
        self.show_dialog(dialog, PickFor::Option(id));
    }

    fn pick_dreamcast_discs(&mut self, what: Import) {
        if ANDROID && !activity::all_files_access() {
            self.waits_for_access = Some(PickFor::Import(what));
            activity::ask_all_files_access();
            return;
        }
        self.show_dialog(Dialog::DreamcastDiscs, PickFor::Import(what));
    }

    /// Android's side of the picks: the folder picker's answer, the picker opened once All files access
    /// is on, and the content:// answers of the files read by path (a Dolphin card, the Dreamcast discs)
    /// turned into their paths.
    fn android_picks(&mut self, launcher: &Launcher, picks: &mut Vec<Pick>) {
        if let Some(id) = self.folder_pending {
            // None while it is open and when it was cancelled; a cancel leaves this waiting until the
            // next pick, which does no harm.
            if let Some(folder) = activity::take_picked_folder() {
                self.folder_pending = None;
                if folder.starts_with(b"?") {
                    self.notes.insert(
                        id,
                        "That folder has no path the game can read (a cloud app's?): choose one on this device or \
                         its microSD card.",
                    );
                } else {
                    picks.push(Pick { to: PickFor::Option(id), paths: vec![folder] });
                }
            }
        }
        if self.waits_for_access.is_some() && activity::all_files_access() {
            match self.waits_for_access.take() {
                Some(PickFor::Import(what)) => self.pick_dreamcast_discs(what),
                Some(PickFor::Option(id)) => {
                    if let Some(option) = launcher.find(id) {
                        self.pick_option(id, option.kind);
                    }
                }
                None => {}
            }
        }
        for pick in picks {
            if matches!(pick.to, PickFor::Option(id) if reads_documents(id)) {
                continue;
            }
            for path in pick.paths.iter_mut().filter(|path| is_document(path)) {
                if let Some(real) = activity::document_path(path) {
                    *path = real;
                }
            }
        }
    }

    /// Once a frame: moves the dialogs' answers into the settings, starts an import the player picked
    /// discs for, and points a finished one's option at what it made.
    pub fn take_picks(&mut self, launcher: &Launcher, settings: &mut Settings) {
        let mut picks = std::mem::take(&mut *self.picks.lock().unwrap_or_else(PoisonError::into_inner));
        if ANDROID {
            self.android_picks(launcher, &mut picks);
        }
        for Pick { to, mut paths } in picks {
            match to {
                PickFor::Import(what) => self.import_from(what, finding::with_other_disc(paths)),
                PickFor::Option(id) => {
                    settings.set(id, paths.swap_remove(0));
                    settings.set(&format!("{id}.use"), "on");
                }
            }
        }
        for (what, id) in [
            (Import::Music, "dreamcast_music"),
            (Import::Textures, "dreamcast_textures"),
            // An imported disc takes its image's place in the row.
            (Import::European, "eu_disc"),
            (Import::Japanese, "jp_disc"),
        ] {
            if let Some(made) = self.job(what).take_finished() {
                self.import_versions.remove(&made);
                self.is_disc.clear();
                self.is_chinese.clear();
                keep_import(settings, id, made);
            }
        }
        self.disc = launcher.get(settings, "disc").into();
        self.eu_disc = launcher.get(settings, "eu_disc").into();
        self.jp_disc = launcher.get(settings, "jp_disc").into();
        if self.disc_path.0 != self.disc {
            let path = if ANDROID && is_document(&self.disc) {
                activity::document_path(&self.disc).unwrap_or_default()
            } else {
                self.disc.clone()
            };
            self.disc_path = (self.disc.clone(), path);
        }
    }

    /// Imports the Dreamcast's music or textures from these discs.
    fn import_from(&mut self, what: Import, discs: Vec<Vec<u8>>) {
        if what == Import::Textures {
            let gamecube = self.disc_path.1.clone();
            dreamcast::start_textures(&mut self.textures, gamecube, discs, own_folder("dctextures"));
        } else {
            dreamcast::start_music(&mut self.music, discs, own_folder("dcmusic"));
        }
    }

    // ---- The controls ---------------------------------------------------------------------------------

    /// A key pressed in the window (not a repeat).
    pub fn key_down(&mut self, scancode: i32) {
        if let Some(Waiting { to: Listening { row, button: false }, .. }) = self.waiting {
            log!(Info, "controls: {} on {}", bindings::key_name(scancode), CONTROL_LABELS[row].name);
            pad::set_key(row, scancode);
            self.answered();
        }
    }

    fn answered(&mut self) {
        self.waiting = None;
        self.settling = true;
    }

    /// Once a frame: controller 1's next button for a waiting control, the time limit, and whether the
    /// answer is let go yet.
    pub fn poll(&mut self) {
        if self.waiting.as_ref().is_some_and(|waiting| waiting.since.elapsed() > LISTEN_FOR) {
            self.waiting = None;
        }
        let held = pad::held();
        if let Some(Waiting { to: Listening { row, button: true }, released, .. }) = &mut self.waiting {
            match held {
                None => *released = true,
                Some(button) if *released => {
                    let row = *row;
                    log!(Info, "controls: controller button {button} on {}", CONTROL_LABELS[row].name);
                    pad::set_button(row, button);
                    self.answered();
                }
                Some(_) => {}
            }
        }
        self.settling = self.settling && (held.is_some() || system::any_key_held());
    }

    // ---- What the rows say -------------------------------------------------------------------------------

    fn disc_status(&mut self, path: &[u8]) -> Option<Status> {
        if self.import_version(path) != 0 {
            let text =
                "This is an imported disc: it holds only what the game borrows. Choose a full disc image to play from.";
            return status(false, text);
        }
        // Opening it is the check main makes too.
        let check = || finding::readable(path) && system::opens_as_disc(path);
        let opens = *self.opens_as_disc.entry(path.into()).or_insert_with(check);
        status(opens, if opens { "Aboard: the disc opens." } else { "This doesn't open as a GameCube disc image." })
    }

    fn second_disc_status(&mut self, id: DiscId, path: &[u8]) -> Option<Status> {
        let good = self.is_disc(id, path);
        let imported = good && self.import_version(path) != 0;
        if id == DiscId::Japanese && good && self.is_chinese(path) {
            let text = if imported {
                "Aboard: the Japanese disc's Chinese translation, imported. Choose Chinese under Text language."
            } else {
                "Aboard: the Japanese disc's Chinese translation. Choose Chinese under Text language."
            };
            return status(true, text);
        }
        let text = match (id, good, imported) {
            (DiscId::European, false, _) => "This isn't Skies of Arcadia Legends from Europe (GEAP8P).",
            (DiscId::European, _, true) => "Aboard: the European disc, imported.",
            (DiscId::European, _, false) => "Aboard: the European disc opens.",
            (DiscId::Japanese, false, _) => "This isn't Eternal Arcadia Legends for the GameCube (GEAJ8P).",
            (DiscId::Japanese, _, true) => "Aboard: the Japanese disc, imported.",
            (DiscId::Japanese, _, false) => "Aboard: the Japanese disc opens.",
        };
        status(good, text)
    }

    fn font_status(&mut self, path: &[u8]) -> Option<Status> {
        if !finding::readable(path) {
            return status(false, "There's no file here any more: the game will use its built-in font instead.");
        }
        if !*self.is_font.entry(path.into()).or_insert_with(|| system::is_font(path)) {
            return status(false, "This isn't a GameCube font: the game will use its built-in one instead.");
        }
        let place = self.found_font.as_ref().filter(|(found, _)| found == path).map(|(_, place)| *place);
        status(true, place.unwrap_or("Aboard."))
    }
}

/// Whether a file option's file is read through SDL, so that a picked document will do. The rest want a
/// path, which a file in a cloud app doesn't have.
fn reads_documents(id: &str) -> bool {
    matches!(id, "disc" | "font" | "eu_disc" | "jp_disc")
}

/// Points option `id` at a finished import, switched on, and saves that much at once: the other
/// settings wait for Set Sail, but the player may now put the discs away and stay ashore.
fn keep_import(settings: &mut Settings, id: &str, path: Vec<u8>) {
    for (key, value) in [(id.to_string(), path), (format!("{id}.use"), b"on".to_vec())] {
        entry::save_setting(&key, &value);
        settings.set(&key, value);
    }
}

fn no_disc_yet() -> Option<Status> {
    let folder = system::user_folder();
    if ANDROID {
        // The picker works; copying the file into the app's folder does too.
        let text = format!(
            "Choose it on this device, or copy it into {} (adb push, or a computer's USB file transfer) and open the \
             game again.",
            show(&folder)
        );
        status(false, text)
    } else if system::steam_deck() {
        // The picker may not show in Game Mode: say where the game looks.
        let text = format!(
            "Copy it into {} or Emulation/roms/gc (EmuDeck's), or pick it in Desktop Mode.",
            show(&folder)
        );
        status(false, text)
    } else {
        None
    }
}

fn folder_status(path: &[u8]) -> Option<Status> {
    if to_path(path).is_dir() {
        return None;
    }
    if ANDROID && !path.starts_with(&system::user_folder()) && !activity::all_files_access() {
        let text = "Skies Eternal needs All files access to read this folder: press Choose folder... to allow it.";
        return status(false, text);
    }
    status(false, "This folder isn't there any more.")
}

impl Host for GameHost {
    /// The European disc holds French, German and Spanish itself (decision 0047), so the Text language
    /// row offers them without a second disc.
    fn disc_european(&mut self) -> bool {
        if let Some(allowed) = self.in_game {
            return allowed;
        }
        let disc = self.disc.clone();
        !disc.is_empty() && self.is_disc(DiscId::European, &disc)
    }

    fn pick(&mut self, option: &Opt) {
        self.pick_option(option.id, option.kind);
    }

    fn open_folder(&mut self, path: &[u8]) {
        let _ = std::fs::create_dir_all(to_path(path)); // opening it says when it isn't there
        system::open_url(&[b"file://", path].concat());
    }

    fn open_url(&mut self, url: &[u8]) {
        system::open_url(url);
    }

    fn share_log(&mut self) {
        activity::share_log();
    }

    fn system_dark(&mut self) -> bool {
        system::dark()
    }

    fn keep_setting(&mut self, id: &str, value: &str) {
        super::entry::keep_setting(id, value.as_bytes());
    }

    fn status(&mut self, option: &Opt, settings: &Settings) -> Option<Status> {
        let value = |id: &str| settings.values.get(id.as_bytes()).map_or(&[][..], |value| value);
        let path = value(option.id);
        if let Some(note) = self.notes.get(option.id) {
            return status(false, *note);
        }
        // The font is optional: without one, the game uses the free stand-in built into it.
        if option.id == "font" && (path.is_empty() || value("font.use") == b"off") {
            return status(true, BUILT_IN_FONT);
        }
        match option.id {
            "disc" if path.is_empty() => no_disc_yet(),
            _ if path.is_empty() => None,
            "disc" => self.disc_status(path),
            "eu_disc" => self.second_disc_status(DiscId::European, path),
            "jp_disc" => self.second_disc_status(DiscId::Japanese, path),
            "font" => self.font_status(path),
            _ if option.kind != Kind::File => folder_status(path),
            _ if is_document(path) => {
                status(false, "This file has no path the game can read: choose one on this device or its microSD card.")
            }
            _ if !finding::readable(path) => status(false, "There's no file here any more."),
            _ => status(true, "Aboard."),
        }
    }

    fn hint(&mut self, option: &Opt, settings: &Settings) -> Option<String> {
        let value = |id: &str| settings.values.get(id.as_bytes()).map_or(&[][..], |value| value);
        let path = value(option.id);
        if path.is_empty() {
            return None;
        }
        if matches!(option.id, "eu_disc" | "jp_disc") {
            let version = self.import_version(path);
            let old = version != 0 && version < system::DISC_IMPORT_VERSION;
            return old.then(|| {
                "Imported by an older version of the game, so some of it is missing: choose the full disc image and \
                 import it again."
                    .into()
            });
        }
        if option.id != "dreamcast_music" || value("gamecube_intro_music") == b"on" {
            return None;
        }
        // A stat a frame; the manifest is read again only when it changes (an import).
        let folder = to_path(path);
        let written = std::fs::metadata(folder.join("manifest.json")).and_then(|about| about.modified()).ok()?;
        let old = match &self.opening {
            Some((checked, time, old)) if checked == path && *time == written => *old,
            _ => {
                let old = dreamcast::opening_at_dreamcast_tempo(&folder);
                self.opening = Some((path.into(), written, old));
                old
            }
        };
        old.then(|| OLD_OPENING_HINT.into())
    }

    fn shown_path(&mut self, path: &[u8]) -> Vec<u8> {
        if ANDROID && is_document(path) {
            let name = self.document_names.entry(path.into()).or_insert_with(|| activity::document_name(path));
            if let Some(name) = name {
                return name.clone();
            }
        }
        path.into()
    }

    fn waits_for_start(&mut self, option: &Opt) -> bool {
        !option.owners.iter().any(|flag| system::option_live(flag))
    }

    fn shaders_queued(&mut self) -> u32 {
        system::shaders_queued()
    }

    fn import_state(&mut self, what: Import) -> DiscImport {
        let mut state = self.job(what).state();
        let second = match what {
            Import::European => Some((DiscId::European, self.eu_disc.clone())),
            Import::Japanese => Some((DiscId::Japanese, self.jp_disc.clone())),
            Import::Music | Import::Textures => None,
        };
        if let Some((id, path)) = second {
            state.available = !path.is_empty() && self.is_disc(id, &path) && self.import_version(&path) == 0;
            return state;
        }
        state.available = self.dcaudio;
        if ANDROID {
            // dcaudio reads the discs by path (and a .gdi's tracks beside it), so picking them needs All
            // files access, which the button asks for first.
            let waits = matches!(self.waits_for_access, Some(PickFor::Import(import)) if import == what);
            state.hint = if waits {
                "Turn on All files access for Skies Eternal, then come back: the picker opens.".into()
            } else {
                format!(
                    "Choose your Skies of Arcadia Dreamcast discs (.chd files, or a .gdi with its tracks beside it), \
                     or copy them into {} and they show up here.",
                    show(&system::user_folder())
                )
            };
        }
        if self.dreamcast_looked.is_none_or(|looked| looked.elapsed() > LOOK_AGAIN) {
            self.dreamcast_discs = finding::dreamcast_discs(&self.disc_path.1);
            self.dreamcast_looked = Some(Instant::now());
        }
        state.discs.clone_from(&self.dreamcast_discs);
        state
    }

    fn start_import(&mut self, what: Import, choose: bool) {
        match what {
            Import::European => {
                second_disc::start(&mut self.european, DiscId::European, self.eu_disc.clone(), own_folder("discs"));
            }
            Import::Japanese => {
                second_disc::start(&mut self.japanese, DiscId::Japanese, self.jp_disc.clone(), own_folder("discs"));
            }
            _ if choose => self.pick_dreamcast_discs(what),
            _ => self.import_from(what, self.dreamcast_discs.clone()),
        }
    }

    fn cancel_import(&mut self, what: Import) {
        self.job(what).cancel();
    }

    fn controls(&mut self) -> ControlsView {
        let controller = pad::name();
        let rows = (0..CONTROL_LABELS.len()).map(|control| {
            let button_settable = !controller.is_empty() && pad::takes_button(control);
            ControlRow {
                key: pad::key(control).map(bindings::key_name).unwrap_or_default(),
                button: if button_settable {
                    pad::button(control).map(bindings::button_name).unwrap_or_default()
                } else {
                    bindings::fixed_name(control).into()
                },
                button_settable,
            }
        });
        ControlsView {
            rows: rows.collect(),
            layout: pad::layout(),
            listening: self.waiting.as_ref().map(|waiting| waiting.to),
            controller,
        }
    }

    fn listen(&mut self, to: Listening) {
        self.waiting = Some(Waiting { to, since: Instant::now(), released: false });
    }

    fn stop_listening(&mut self) {
        self.waiting = None;
    }

    fn capturing(&mut self) -> bool {
        self.waiting.is_some() || self.settling
    }

    fn use_layout(&mut self, layout: usize) {
        pad::use_layout(layout);
    }

    fn reset_controller(&mut self) {
        pad::reset_controller();
    }
}
