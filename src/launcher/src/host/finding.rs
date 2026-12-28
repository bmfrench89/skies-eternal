//! Where the player's discs and font may already be.

use super::system;
use crate::paths::{from_path, to_path};
use std::path::{Path, PathBuf};

/// A file the Android file picker gave: a content:// address, which SDL opens (and so aurora's disc
/// reader and the font loader, which read through SDL) but the filesystem calls don't
/// (docs/android.md).
pub fn is_document(path: &[u8]) -> bool {
    path.starts_with(b"content://")
}

/// Whether a file option's file is there to read: a picked document that still opens (the player may
/// have deleted it, or taken the grant away), or a file on disk.
pub fn readable(path: &[u8]) -> bool {
    if is_document(path) {
        system::opens(path)
    } else {
        !path.is_empty() && to_path(path).is_file()
    }
}

fn joined(folder: Vec<u8>, rest: &str) -> Vec<u8> {
    [&folder, rest.as_bytes()].concat()
}

/// The GameCube font, if it is beside the game, in the folder it started from, or in Dolphin's GC
/// folder, where Dolphin keeps the copy it dumps; and what the font's row says of it.
pub fn font() -> Option<(Vec<u8>, &'static str)> {
    const DOLPHIN: &str = "Found in Dolphin's GC folder.";
    const NAME: &str = "font_western.bin";
    let mut places = vec![
        (joined(system::user_folder(), NAME), "Found in the game's own folder."),
        (NAME.into(), "Found in the folder the game started from."),
    ];
    places.extend(system::base_folder().map(|base| (joined(base, NAME), "Found beside the game.")));
    if let Some(home) = system::home_folder() {
        for folder in [
            "Library/Application Support/Dolphin",
            ".local/share/dolphin-emu",
            ".dolphin-emu",
            ".var/app/org.DolphinEmu.dolphin-emu/data/dolphin-emu",
        ] {
            places.push((joined(home.clone(), &format!("{folder}/GC/{NAME}")), DOLPHIN));
        }
    }
    // Dolphin's folder in Documents (Windows, and some Linux setups). Not on the Mac, where Dolphin
    // never uses it and merely looking in Documents makes macOS ask the player to let the app see that
    // folder, on the launcher's first start (docs/macos.md).
    if !cfg!(target_os = "macos") {
        let documents = system::documents_folder();
        places.extend(documents.map(|folder| (joined(folder, &format!("Dolphin Emulator/GC/{NAME}")), DOLPHIN)));
    }
    if let Some(folder) = std::env::var_os("APPDATA") {
        let folder = crate::paths::name_bytes(&folder);
        places.push((joined(folder, &format!("/Dolphin Emulator/GC/{NAME}")), DOLPHIN));
    }
    let (path, place) = places.into_iter().find(|(path, _)| to_path(path).is_file())?;
    let path = std::path::absolute(to_path(&path)).map_or(path, |path| from_path(&path));
    Some((path, place))
}

/// A folder, and whether every disc in it counts or only those named for Skies of Arcadia
/// ("arcadia", any case), as in a folder that holds other games' discs.
type Place = (PathBuf, Which);

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Which {
    Any,
    Named,
}

impl Which {
    fn takes(self, name: &Path) -> bool {
        self == Which::Any || lower(name).contains("arcadia")
    }
}

fn lower(name: &Path) -> String {
    name.to_string_lossy().to_ascii_lowercase()
}

fn has_extension(path: &Path, wanted: &[&str]) -> bool {
    path.extension().is_some_and(|extension| wanted.iter().any(|one| extension.eq_ignore_ascii_case(one)))
}

/// What is in a folder; nothing when it can't be read.
fn entries(folder: &Path) -> impl Iterator<Item = PathBuf> {
    std::fs::read_dir(folder).into_iter().flatten().flatten().map(|entry| entry.path())
}

/// The first disc image in the folder, by name.
fn disc_in((folder, which): &Place) -> Option<PathBuf> {
    const IMAGES: [&str; 7] = ["iso", "gcm", "rvz", "ciso", "gcz", "wbfs", "nfs"];
    let is_one = |path: &PathBuf| {
        has_extension(path, &IMAGES) && which.takes(Path::new(path.file_name().unwrap_or_default())) && path.is_file()
    };
    entries(folder).filter(is_one).min_by_key(|path| from_path(path))
}

/// A Steam Deck emulation setup's folders for one system's discs (roms/gc, roms/dreamcast), as they
/// exist: EmuDeck's Emulation folder in the home folder, then on each microSD card or drive SteamOS
/// mounts under /run/media, in name order. Both spellings, Emulation and emulation: an OLED Deck's
/// EmuDeck on its microSD card had the lowercase one, with ~/emulation linking to it (2026-12-08).
/// Each folder once, though a case-insensitive card or the link answers to two names.
fn emulation_folders(system: &str) -> Vec<Place> {
    if !cfg!(target_os = "linux") {
        return Vec::new();
    }
    let mut media: Vec<PathBuf> =
        ["/run/media", "/run/media/deck"].iter().flat_map(|mounts| entries(Path::new(mounts))).collect();
    media.sort_by_key(|path| from_path(path));
    let home = system::home_folder().map(|home| to_path(&home));
    emulation_folders_in(home.into_iter().chain(media), system)
}

fn emulation_folders_in(roots: impl IntoIterator<Item = PathBuf>, system: &str) -> Vec<Place> {
    let mut seen = Vec::new();
    let mut folders = Vec::new();
    for root in roots {
        for name in ["Emulation", "emulation"] {
            let folder = root.join(name).join("roms").join(system);
            match folder.canonicalize() {
                Ok(real) if real.is_dir() && !seen.contains(&real) => {
                    seen.push(real);
                    folders.push((folder, Which::Named));
                }
                _ => {}
            }
        }
    }
    folders
}

/// A disc image the player has put where the game can find it: the first by name in the port's own
/// folder (on Android, the way to give the game its disc without the file picker) or beside the game
/// (an unpacked download), else one named for Skies of Arcadia in a Steam Deck emulation setup's
/// GameCube folder. The same choice every time.
pub fn disc() -> Option<Vec<u8>> {
    let own = [Some(system::user_folder()), system::base_folder()];
    let own = own.into_iter().flatten().filter(|folder| !folder.is_empty());
    let mut places = own.map(|folder| (to_path(&folder), Which::Any)).chain(emulation_folders("gc"));
    places.find_map(|place| disc_in(&place)).map(|path| from_path(&path))
}

/// Dreamcast disc images for Skies of Arcadia (.chd, or .gdi with its tracks) where they may be: the
/// port's own folder (where an Android player copies them; any there counts), beside the game, in the
/// folder of the GameCube disc, and in a Steam Deck emulation setup's Dreamcast folder.
pub fn dreamcast_discs(gamecube_disc: &[u8]) -> Vec<Vec<u8>> {
    let mut places = vec![(to_path(&system::user_folder()), Which::Any)];
    places.extend(system::base_folder().map(|base| (to_path(&base), Which::Named)));
    if !gamecube_disc.is_empty() && !is_document(gamecube_disc) {
        places.extend(to_path(gamecube_disc).parent().map(|folder| (folder.into(), Which::Named)));
    }
    places.extend(emulation_folders("dreamcast"));
    dreamcast_discs_in(&places)
}

fn dreamcast_discs_in(places: &[Place]) -> Vec<Vec<u8>> {
    let mut found: Vec<Vec<u8>> = Vec::new();
    for (root, which) in places.iter().filter(|(root, _)| !root.as_os_str().is_empty()) {
        // The folder and its subfolders: a .gdi comes in a folder of its own, with its tracks.
        let mut files = Vec::new();
        for path in entries(root) {
            if path.is_dir() && !path.is_symlink() {
                files.extend(entries(&path));
            } else {
                files.push(path);
            }
        }
        files.retain(|path| {
            has_extension(path, &["chd", "gdi"]) && which.takes(path.strip_prefix(root).unwrap_or(path)) && path.is_file()
        });
        let mut here: Vec<Vec<u8>> = files.iter().map(|path| from_path(path)).collect();
        here.sort();
        for path in here {
            if !found.contains(&path) {
                found.push(path);
            }
        }
    }
    found
}

/// The discs to import when the player picked these: the picks, and for a lone "Disc 1" the "Disc 2"
/// beside it.
pub fn with_other_disc(mut picked: Vec<Vec<u8>>) -> Vec<Vec<u8>> {
    if let [one] = picked.as_slice() {
        picked.extend(other_disc(one));
    }
    picked
}

fn other_disc(path: &[u8]) -> Option<Vec<u8>> {
    // "... (Disc 1).chd", or a .gdi in "... (Disc 1)/": the same with a 2.
    let low = path.to_ascii_lowercase();
    let marks = ["disc 1", "disc1", "disc_1", "disk 1", "disk1", "cd1", "cd 1"];
    let end = marks.iter().find_map(|mark| {
        low.windows(mark.len()).rposition(|part| part == mark.as_bytes()).map(|at| at + mark.len())
    })?;
    let mut other = path.to_vec();
    other[end - 1] = b'2';
    let (path, other_path) = (to_path(path), to_path(&other));
    if other_path.is_file() {
        return Some(other);
    }
    // A .gdi in its own folder may be named for nothing: the other folder's .gdi.
    let folder = other_path.parent().filter(|folder| path.parent() != Some(folder))?;
    let extension = path.extension()?.to_str()?;
    entries(folder).filter(|entry| has_extension(entry, &[extension])).map(|entry| from_path(&entry)).min()
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A folder with these empty files in it, gone when the test ends.
    struct Files(PathBuf);

    impl Files {
        fn new(test: &str, files: &[&str]) -> Files {
            let root = std::env::temp_dir().join(format!("skies-finding-{test}-{}", std::process::id()));
            for file in files {
                let path = root.join(file);
                std::fs::create_dir_all(path.parent().unwrap()).unwrap();
                std::fs::write(path, "").unwrap();
            }
            Files(root)
        }
        fn path(&self, file: &str) -> Vec<u8> {
            from_path(&self.0.join(file))
        }
    }

    impl Drop for Files {
        fn drop(&mut self) {
            let _ = std::fs::remove_dir_all(&self.0);
        }
    }

    #[test]
    fn the_first_disc_by_name() {
        let files = Files::new("disc", &["b.iso", "Skies of ARCADIA.RVZ", "a.txt", "z.gcm", "c.iso/in.txt"]);
        let found = |which| disc_in(&(files.0.clone(), which)).map(|path| from_path(&path));
        assert_eq!(found(Which::Any), Some(files.path("Skies of ARCADIA.RVZ")));
        assert_eq!(found(Which::Named), Some(files.path("Skies of ARCADIA.RVZ")));
        assert_eq!(disc_in(&(files.0.join("c.iso"), Which::Any)), None);
        assert_eq!(disc_in(&(files.0.join("nowhere"), Which::Any)), None);
    }

    #[test]
    fn dreamcast_discs_one_folder_down() {
        let files = Files::new(
            "dreamcast",
            &["Arcadia (Disc 2).chd", "Arcadia (Disc 1).chd", "Arcadia gdi/disc.gdi", "Crazy.chd", "a/b/arcadia.chd"],
        );
        let place = |which| (files.0.clone(), which);
        let named = ["Arcadia (Disc 1).chd", "Arcadia (Disc 2).chd", "Arcadia gdi/disc.gdi"].map(|file| files.path(file));
        assert_eq!(dreamcast_discs_in(&[place(Which::Named), place(Which::Named)]), named);
        assert_eq!(dreamcast_discs_in(&[place(Which::Any)]).len(), 4);
    }

    #[test]
    fn a_lone_disc_1_brings_its_disc_2() {
        let files = Files::new(
            "other",
            &["Skies (Disc 1).chd", "Skies (Disc 2).chd", "gdi cd1/x.gdi", "gdi cd2/y.GDI", "lone/Disc 1.chd", "lone/B.chd"],
        );
        let with_other = |file: &str| with_other_disc(vec![files.path(file)]);
        let both = |one: &str, two: &str| vec![files.path(one), files.path(two)];
        assert_eq!(with_other("Skies (Disc 1).chd"), both("Skies (Disc 1).chd", "Skies (Disc 2).chd"));
        assert_eq!(with_other("gdi cd1/x.gdi"), both("gdi cd1/x.gdi", "gdi cd2/y.GDI"));
        assert_eq!(with_other("Skies (Disc 2).chd"), [files.path("Skies (Disc 2).chd")]);
        assert_eq!(with_other("lone/Disc 1.chd"), [files.path("lone/Disc 1.chd")]);
        let two = both("lone/Disc 1.chd", "lone/B.chd");
        assert_eq!(with_other_disc(two.clone()), two);
    }

    #[cfg(unix)]
    #[test]
    fn a_deck_folder_counts_once() {
        let files = Files::new("deck", &["card/emulation/roms/gc/x.iso", "home/x"]);
        std::os::unix::fs::symlink(files.0.join("card/emulation"), files.0.join("home/Emulation")).unwrap();
        let found = emulation_folders_in([files.0.join("home"), files.0.join("card")], "gc");
        assert_eq!(found, [(files.0.join("home/Emulation/roms/gc"), Which::Named)]);
        assert!(emulation_folders_in([files.0.join("card")], "dreamcast").is_empty());
    }
}
