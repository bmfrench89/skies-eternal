//! What the screen asks of the program running it.

use crate::options::Opt;
use crate::settings::Settings;

/// The imports, each with a panel under its option's row: the Dreamcast discs' music and textures,
/// and what the game uses of the European and Japanese discs.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Import {
    Music,
    Textures,
    European,
    Japanese,
}

#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub enum Phase {
    #[default]
    Idle,
    Running,
    Done,
    Failed,
}

/// An import as the screen shows it. For the European and Japanese discs only the phase, how far
/// it is, the message and `available` count.
#[derive(Clone, Debug)]
pub struct DiscImport {
    pub phase: Phase,
    /// Renders finished, and all of them (songs and stems); for the others, how far along it is
    /// out of 1000.
    pub done: u32,
    pub total: u32,
    /// The last one finished, "m0231_0"; what it is doing.
    pub song: String,
    /// Since it started.
    pub seconds: f64,
    /// Done: what came aboard. Failed: why.
    pub message: String,
    /// dcaudio is beside the game; for the European and Japanese discs, the row's disc is an image
    /// that can be imported.
    pub available: bool,
    /// A file dialog can give the discs (not on Android).
    pub can_choose: bool,
    /// Where to put the discs, when no dialog can.
    pub hint: String,
    /// Dreamcast discs found where the game looks.
    pub discs: Vec<Vec<u8>>,
}

impl Default for DiscImport {
    fn default() -> DiscImport {
        DiscImport {
            phase: Phase::Idle,
            done: 0,
            total: 0,
            song: String::new(),
            seconds: 0.0,
            message: String::new(),
            available: false,
            can_choose: true,
            hint: String::new(),
            discs: Vec::new(),
        }
    }
}

/// The Dreamcast soundtrack row's hint (`Host::hint`) for a folder imported before the opening's
/// song was retimed.
pub const OLD_OPENING_HINT: &str =
    "Imported before 1.4.2, so the opening's song runs a little ahead of the scene: import again to get it in time.";

/// Whether a path option's file will do.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Status {
    pub text: String,
    pub good: bool,
}

/// One control as the Controls deck shows it.
#[derive(Clone, Debug, Default)]
pub struct ControlRow {
    /// The key's name, or empty for none.
    pub key: String,
    /// The controller's button, or what a fixed control is on.
    pub button: String,
    /// A controller is there and this control takes a button.
    pub button_settable: bool,
}

/// What waits for a key or a button.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Listening {
    pub row: usize,
    /// For a controller's button, not a key.
    pub button: bool,
}

/// Controller 1's keys and buttons, a row for each of controls.h's `SKIES_CONTROL_*`.
#[derive(Clone, Debug, Default)]
pub struct ControlsView {
    pub rows: Vec<ControlRow>,
    /// The keyboard layout the keys are (`SKIES_LAYOUT_*`), if they are one.
    pub layout: Option<usize>,
    /// Controller 1's name, or empty with none.
    pub controller: String,
    pub listening: Option<Listening>,
}

pub trait Host {
    /// Whether the chosen disc is the European one (`Launcher::disc_european`).
    fn disc_european(&mut self) -> bool;
    /// Opens a file or folder dialog for a path option; the answer goes in the settings when the
    /// player picks.
    fn pick(&mut self, option: &Opt);
    /// Opens a folder in the system's file browser.
    fn open_folder(&mut self, path: &[u8]);
    /// Opens a web page in the system's browser.
    fn open_url(&mut self, url: &[u8]);
    /// Android: opens the system's share sheet with the log and the last crash's report.
    fn share_log(&mut self);
    /// A line on whether a path option's file will do, when there is something to say.
    fn status(&mut self, option: &Opt, settings: &Settings) -> Option<Status>;
    /// A quieter line under it, on something the player may want to do: a Dreamcast soundtrack
    /// imported before its opening song was retimed.
    fn hint(&mut self, _option: &Opt, _settings: &Settings) -> Option<String> {
        None
    }
    /// How a path option's value is shown: a file the Android picker gave by its name, not its
    /// content:// address.
    fn shown_path(&mut self, path: &[u8]) -> Vec<u8> {
        path.into()
    }
    /// Whether the system's own look is dark, which the sky follows until the player chooses.
    fn system_dark(&mut self) -> bool {
        false
    }
    /// Keeps one setting now, without waiting for Set Sail.
    fn keep_setting(&mut self, _id: &str, _value: &str) {}
    /// In the game (`Screen::in_game`): a change to the option waits for the game's next start.
    fn waits_for_start(&mut self, _option: &Opt) -> bool {
        false
    }
    /// Shader pipelines still compiling (shown as the crew caulking the hull).
    fn shaders_queued(&mut self) -> u32;

    fn import_state(&mut self, what: Import) -> DiscImport;
    /// Starts it from the discs found, or with `choose` from discs the player picks in a file
    /// dialog.
    fn start_import(&mut self, what: Import, choose: bool);
    fn cancel_import(&mut self, what: Import);

    /// The Controls deck: the keys and buttons now.
    fn controls(&mut self) -> ControlsView;
    /// Listens for the next key (or a controller's button), which goes on the row and is saved.
    fn listen(&mut self, to: Listening);
    fn stop_listening(&mut self);
    /// True while a row listens and until the key or button that answered it is let go, so the
    /// launcher's own keys (Escape quits) wait.
    fn capturing(&mut self) -> bool;
    /// Puts a whole keyboard layout on the keys.
    fn use_layout(&mut self, layout: usize);
    /// Gives the controller its own buttons back.
    fn reset_controller(&mut self);
}
