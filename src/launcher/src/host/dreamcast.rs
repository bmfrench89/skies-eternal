//! Importing the Dreamcast's soundtrack and textures from the player's own discs (docs/launcher.md,
//! "Dreamcast soundtrack"; docs/restorations.md). dcaudio (tools/dcaudio), a separate program
//! shipped beside the game, reads the discs; the game only starts it and reads its output, and links
//! none of it, because dcaudio is GPLv3 (decision 0018).
//!
//! It prints one line a step (tools/dcaudio/dcaudio.c): "renders N" once, "done K/N LABEL: ..." as
//! each song or stem is written, "error MESSAGE" if it fails, and "finished N songs ..." at the end.

use super::job::{Ended, Job, Shared};
use super::system::{self, log, show, TextureHost};
use crate::paths::{from_path, to_path};
use std::io;
use std::path::{Path, PathBuf};
use std::sync::atomic::AtomicBool;

/// The new game's opening scene is cut to the GameCube's m0372, which the Dreamcast plays 1.6%
/// faster, so the import renders the opening's song at this beat instead of its own 722 ms: 734 ms
/// stays within 0.07 s of the GameCube's through the scene (docs/audio.md, "The opening's song").
/// dcaudio itself renders what the discs hold unless told.
const OPENING_TEMPO: &str = "m0372_0=734";

const NO_PROGRAM: &str = "The importer (dcaudio) isn't beside the game.";
const NO_DISCS: &str = "No Dreamcast discs to import from.";

/// Where dcaudio is: beside the game, or on Android in the app's native library folder. None when it
/// isn't there.
pub fn program() -> Option<Vec<u8>> {
    let candidates = if cfg!(target_os = "android") {
        system::activity::library_folder().map(|here| to_path(&here).join("libdcaudio.so")).into_iter().collect()
    } else if let Some(here) = system::base_folder() {
        let here = to_path(&here);
        if cfg!(windows) {
            vec![here.join("dcaudio.exe")]
        } else {
            // SDL's base path is Resources in an app bundle.
            vec![here.join("dcaudio"), here.join("../MacOS/dcaudio")]
        }
    } else {
        Vec::new()
    };
    candidates.iter().find(|path| path.is_file()).map(|path| from_path(path))
}

/// The folder an import writes until it is done.
fn staging(out: &Path) -> PathBuf {
    with_ending(out, ".importing")
}

fn with_ending(path: &Path, ending: &str) -> PathBuf {
    let mut name = path.as_os_str().to_owned();
    name.push(ending);
    name.into()
}

/// Moves a finished import into place: the old folder aside, the new one in, the old one gone. When
/// the new one can't be moved, the old one goes back.
fn put_in_place(staging: &Path, out: &Path) -> io::Result<()> {
    let old = with_ending(out, ".old");
    let _ = std::fs::remove_dir_all(&old);
    if out.exists() {
        std::fs::rename(out, &old)?;
    }
    if let Err(why) = std::fs::rename(staging, out) {
        let _ = std::fs::rename(&old, out);
        return Err(why);
    }
    let _ = std::fs::remove_dir_all(&old);
    Ok(())
}

// ---- The music --------------------------------------------------------------------------------------

/// What dcaudio's lines have said.
#[derive(Debug, Default, PartialEq)]
struct Told {
    renders: u32,
    done: u32,
    /// The last one finished.
    label: String,
    songs: u32,
    first_error: Option<String>,
    last_line: String,
}

impl Told {
    fn line(&mut self, line: &str) {
        let number = |text: &str| -> Option<u32> {
            let end = text.find(|c: char| !c.is_ascii_digit()).unwrap_or(text.len());
            text[..end].parse().ok()
        };
        if let Some(songs) = line.strip_prefix("finished ").and_then(number) {
            self.songs = songs;
        } else if let Some(renders) = line.strip_prefix("renders ").and_then(number) {
            self.renders = renders;
        } else if let Some((done, rest)) = line.strip_prefix("done ").and_then(|rest| rest.split_once('/')) {
            if let (Some(done), Some(renders)) = (number(done), number(rest)) {
                (self.done, self.renders) = (done, renders);
                let label = rest.split_once(' ').map_or("", |(_, label)| label);
                self.label = label.split([' ', ':']).next().unwrap_or("").into();
            }
        } else if let (Some(error), None) = (line.strip_prefix("error "), &self.first_error) {
            self.first_error = Some(error.into());
        }
        if !line.is_empty() {
            self.last_line = line.into();
        }
    }
}

/// Imports the music from the discs into `folder`, over what it held once it has worked. Does nothing
/// while one runs.
pub fn start_music(job: &mut Job, discs: Vec<Vec<u8>>, folder: Vec<u8>) {
    let Some(program) = program() else {
        return job.refuse(NO_PROGRAM);
    };
    if discs.is_empty() {
        return job.refuse(NO_DISCS);
    }
    log!(Info, "importing the Dreamcast music from {} disc(s) with {}", discs.len(), show(&program));
    job.start(move |shared| import_music(shared, &program, &discs, folder));
}

/// dcaudio's command line for the music.
fn music_args(discs: &[Vec<u8>], out: &Path) -> Vec<Vec<u8>> {
    let mut args = Vec::new();
    for disc in discs {
        args.extend([b"--disc".to_vec(), disc.clone()]);
    }
    args.extend([b"--out".to_vec(), from_path(out), b"--tempo".to_vec(), OPENING_TEMPO.into()]);
    args
}

fn import_music(shared: &Shared, program: &[u8], discs: &[Vec<u8>], folder: Vec<u8>) -> Ended {
    let out = to_path(&folder);
    let staging = staging(&out);
    let _ = std::fs::remove_dir_all(&staging);
    let _ = std::fs::create_dir_all(&staging); // a failure shows as dcaudio's
    let mut told = Told::default();
    let ran = shared.run(program, &music_args(discs, &staging), &mut |line| {
        let line = show(line);
        log!(Info, "dcaudio: {line}");
        told.line(&line);
        shared.show(|state| {
            (state.done, state.total) = (told.done, told.renders);
            state.song.clone_from(&told.label);
        });
    });
    let stopped = match ran {
        _ if shared.is_cancelled() => Some(Ended::Cancelled),
        Ok(status) if status.success() => None,
        Ok(status) => Some(Ended::Failed(match (told.first_error, told.last_line.as_str()) {
            (Some(error), _) => error,
            (None, "") => {
                let code = status.code().unwrap_or(-1);
                format!("The importer stopped without a word (exit status {code}).")
            }
            (None, line) => format!("The importer stopped ({line})."),
        })),
        Err(why) => Some(Ended::Failed(why)),
    };
    if let Some(ended) = stopped {
        let _ = std::fs::remove_dir_all(&staging);
        if let Ended::Failed(why) = &ended {
            log!(Warning, "the Dreamcast music import failed: {why}");
        }
        return ended;
    }
    if let Err(why) = put_in_place(&staging, &out) {
        return Ended::Failed(format!("The music was made, but couldn't be moved into {}: {why}", show(&folder)));
    }
    log!(Info, "the Dreamcast music is in {}", show(&folder));
    let songs = if told.songs > 0 { told.songs } else { told.renders };
    Ended::Done {
        path: folder,
        message: format!(
            "The Dreamcast soundtrack is aboard: {songs} songs from your discs, which the game no longer needs."
        ),
    }
}

/// Whether the soundtrack in `folder` has the opening's song at the Dreamcast's own tempo: an import
/// from before 1.4.2, whose manifest gives m0372_0 no "tempo_ms".
pub fn opening_at_dreamcast_tempo(folder: &Path) -> bool {
    let path = folder.join("manifest.json");
    if !std::fs::metadata(&path).is_ok_and(|about| about.len() <= 16 << 20) {
        return false;
    }
    // "m0372_0": {...}: dcaudio writes a song's entry as one flat object.
    let text = std::fs::read(&path).unwrap_or_default();
    let text = show(&text);
    let entry = text.split_once("\"m0372_0\"").and_then(|(_, rest)| rest.split_once('{'));
    let entry = entry.and_then(|(_, rest)| rest.split_once('}'));
    entry.is_some_and(|(entry, _)| !entry.contains("\"tempo_ms\""))
}

// ---- The textures -----------------------------------------------------------------------------------

/// Runs dcaudio for the texture import and tells `progress` how far it is.
struct Importing<'a, P: Fn(f32, &str)> {
    shared: &'a Shared,
    progress: P,
}

impl<P: Fn(f32, &str)> TextureHost for Importing<'_, P> {
    fn dcaudio(&self, args: &[Vec<u8>], line: &mut dyn FnMut(&[u8])) -> Result<i32, String> {
        let program = program().ok_or(NO_PROGRAM)?;
        self.shared.run(&program, args, line).map(|status| status.code().unwrap_or(-1))
    }
    fn progress(&self, part: f32, doing: &str) {
        (self.progress)(part, doing);
    }
    fn cancelled(&self) -> &AtomicBool {
        self.shared.cancelled()
    }
}

/// Imports the textures from the GameCube's disc and the Dreamcast's into `folder`, over what it held
/// once it has worked. Does nothing while one runs.
pub fn start_textures(job: &mut Job, gamecube: Vec<u8>, discs: Vec<Vec<u8>>, folder: Vec<u8>) {
    if discs.is_empty() {
        return job.refuse(NO_DISCS);
    }
    if gamecube.is_empty() {
        return job.refuse(
            "Choose your GameCube disc first (Disc & Setup): the textures are matched to its own.",
        );
    }
    job.start(move |shared| import_textures(shared, &gamecube, &discs, folder));
}

fn textures_log(folder: &[u8], made: &system::Textures) {
    log!(
        Info,
        "the Dreamcast textures are in {}: {} originals, {} in full size, {} faces, {} clouds{}",
        show(folder),
        made.originals,
        made.full_size,
        made.faces,
        made.clouds,
        if made.pose { " and the victory pose" } else { "" }
    );
}

fn import_textures(shared: &Shared, gamecube: &[u8], discs: &[Vec<u8>], folder: Vec<u8>) -> Ended {
    let out = to_path(&folder);
    let staging = staging(&out);
    let _ = std::fs::remove_dir_all(&staging);
    let progress = |part: f32, doing: &str| {
        shared.show(|state| {
            state.total = 1000;
            state.done = state.done.max((part * 1000.0) as u32);
            state.song = doing.into();
        });
    };
    let host = Importing { shared, progress };
    let made = match system::import_textures(gamecube, discs, &from_path(&staging), &host) {
        Ok(made) if !shared.is_cancelled() => made,
        ended => {
            let _ = std::fs::remove_dir_all(&staging);
            return match ended {
                Err(why) if !shared.is_cancelled() => {
                    log!(Warning, "the Dreamcast texture import failed: {why}");
                    Ended::Failed(why)
                }
                _ => Ended::Cancelled,
            };
        }
    };
    if let Err(why) = put_in_place(&staging, &out) {
        return Ended::Failed(format!("The textures were made, but couldn't be moved into {}: {why}", show(&folder)));
    }
    textures_log(&folder, &made);
    Ended::Done {
        path: folder,
        message: format!(
            "The Dreamcast's textures are aboard: {} originals, {} in full size, {} faces and {} skies{} from your \
             discs, which the game no longer needs.",
            made.originals,
            made.full_size,
            made.faces,
            made.clouds,
            if made.pose { ", with Gilder's smoking victory pose," } else { "" }
        ),
    }
}

// ---- From the command line -----------------------------------------------------------------------------

/// `--import-dreamcast-music`: as the launcher's import does it. Whether it was made.
pub fn music_from_command_line(folder: Vec<u8>, discs: Vec<Vec<u8>>) -> bool {
    let mut job = Job::default();
    start_music(&mut job, discs, folder);
    job.join();
    let done = job.take_finished().is_some();
    let message = job.state().message;
    if done {
        log!(Info, "{message}");
    } else {
        log!(Error, "the Dreamcast music import failed: {message}");
    }
    done
}

/// `--import-dreamcast-textures`: straight into the folder, over what it holds. Whether it was made.
pub fn textures_from_command_line(folder: &[u8], gamecube: &[u8], discs: &[Vec<u8>]) -> bool {
    if gamecube.is_empty() || discs.is_empty() {
        log!(Error, "--import-dreamcast-textures needs --disc and a --dreamcast-disc");
        return false;
    }
    let host = Importing { shared: &Shared::default(), progress: |_: f32, _: &str| () };
    match system::import_textures(gamecube, discs, folder, &host) {
        Ok(made) => {
            textures_log(folder, &made);
            true
        }
        Err(why) => {
            log!(Error, "the Dreamcast texture import failed: {why}");
            false
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn dcaudios_lines_are_read() {
        let mut told = Told::default();
        for line in ["renders 112", "done 3/112 m0231_0: 2:31, 4 stems", "error first", "error second", ""] {
            told.line(line);
        }
        let expected = Told {
            renders: 112,
            done: 3,
            label: "m0231_0".into(),
            songs: 0,
            first_error: Some("first".into()),
            last_line: "error second".into(),
        };
        assert_eq!(told, expected);
        told.line("finished 98 songs in 40 s");
        assert_eq!(told.songs, 98);
        told.line("done with it");
        assert_eq!(told.done, 3);
    }

    #[test]
    fn a_failed_move_keeps_the_old_folder() {
        let work = std::env::temp_dir().join(format!("skies-put-in-place-{}", std::process::id()));
        let (out, staging) = (work.join("dcmusic"), staging(&work.join("dcmusic")));
        std::fs::create_dir_all(&out).unwrap();
        std::fs::write(out.join("old"), "").unwrap();
        assert!(put_in_place(&staging, &out).is_err());
        assert!(out.join("old").exists());
        std::fs::create_dir_all(&staging).unwrap();
        std::fs::write(staging.join("new"), "").unwrap();
        put_in_place(&staging, &out).unwrap();
        assert!(out.join("new").exists() && !out.join("old").exists());
        assert_eq!(std::fs::read_dir(&work).unwrap().count(), 1);
        std::fs::remove_dir_all(&work).unwrap();
    }

    #[test]
    fn an_old_imports_opening_is_known() {
        let folder = std::env::temp_dir().join(format!("skies-opening-{}", std::process::id()));
        std::fs::create_dir_all(&folder).unwrap();
        let old = |manifest: &str| {
            std::fs::write(folder.join("manifest.json"), manifest).unwrap();
            opening_at_dreamcast_tempo(&folder)
        };
        assert!(old(r#"{"m0372_0": {"loop": 1}, "m0373_0": {"tempo_ms": 5}}"#));
        assert!(!old(r#"{"m0372_0": {"loop": 1, "tempo_ms": 734}}"#));
        assert!(!old(r#"{"m0373_0": {}}"#));
        std::fs::remove_dir_all(&folder).unwrap();
        assert!(!opening_at_dreamcast_tempo(&folder));
    }
}
