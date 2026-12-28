//! The scripts folder's `mods/` and its `load_order.txt` (docs/modding/enemy-scripts.md, "Load
//! order").

use crate::paths::{name_bytes, to_path};
use crate::trim;
use std::collections::BTreeSet;
use std::io;
use std::path::Path;

/// A mod's text is shown and written back as bytes, whatever its author saved it as.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Mod {
    /// Its folder's name.
    pub name: Vec<u8>,
    pub enabled: bool,
    /// mod.txt's `name:` line, or empty.
    pub title: Vec<u8>,
    /// Its `author:` line, or empty.
    pub author: Vec<u8>,
    /// Its `link:` line (the original's page), or empty.
    pub link: Vec<u8>,
}

/// The mod in `mods/<name>`, as its mod.txt describes it (an http(s) `link:` only), and whether
/// that says `starts: off`.
fn read_mod(mods_folder: &Path, name: &[u8]) -> (Mod, bool) {
    let mut found = Mod { name: name.into(), ..Mod::default() };
    let mut starts_off = false;
    let text = std::fs::read(mods_folder.join(to_path(name)).join("mod.txt")).unwrap_or_default();
    for line in text.split(|c| *c == b'\n') {
        let Some(colon) = line.iter().position(|c| *c == b':') else {
            continue;
        };
        let value = trim(&line[colon + 1..]);
        match trim(&line[..colon]) {
            b"name" => found.title = value.into(),
            b"author" => found.author = value.into(),
            b"link" if value.starts_with(b"https://") || value.starts_with(b"http://") => found.link = value.into(),
            b"starts" => starts_off = value == b"off",
            _ => {}
        }
    }
    (found, starts_off)
}

/// A language made by a player: a mod whose mod.txt has "language: ca Català" (docs/modding/languages.md).
/// It is in the Text language row, not on the Mods page: choosing it turns it on.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Language {
    pub code: String,
    /// As the language writes it.
    pub name: String,
}

/// The language of the mod in `folder`, as the game reads it (skies_script_mod_language).
fn read_language(folder: &Path) -> Option<Language> {
    let text = std::fs::read(folder.join("mod.txt")).ok()?;
    let text = text.strip_prefix(b"\xEF\xBB\xBF").unwrap_or(&text);
    text.split(|c| *c == b'\n').find_map(|line| {
        let colon = line.iter().position(|c| *c == b':')?;
        if trim(&line[..colon]) != b"language" {
            return None;
        }
        let value = String::from_utf8_lossy(trim(&line[colon + 1..])).into_owned();
        let (code, name) = value.split_once(|c: char| c.is_ascii_whitespace()).unwrap_or((&value, ""));
        let fits = (2..=15).contains(&code.len())
            && code.bytes().all(|c| c.is_ascii_lowercase() || c.is_ascii_digit() || c == b'-');
        let name = if name.trim().is_empty() { code } else { name.trim() };
        fits.then(|| Language { code: code.into(), name: name.into() })
    })
}

/// The folders in `<scripts>/mods`, by name.
fn folders(mods_folder: &Path) -> BTreeSet<Vec<u8>> {
    std::fs::read_dir(mods_folder)
        .into_iter()
        .flatten()
        .flatten()
        .filter(|entry| entry.path().is_dir())
        .map(|entry| name_bytes(&entry.file_name()))
        .collect()
}

/// The language mods in `<scripts>/mods`, by folder name; of two with one code, the first. A folder
/// named `_` or `.` first is off.
pub fn languages(scripts_folder: &Path) -> Vec<Language> {
    let mods_folder = scripts_folder.join("mods");
    let mut found: Vec<Language> = Vec::new();
    for name in folders(&mods_folder).iter().filter(|name| !name.starts_with(b".") && !name.starts_with(b"_")) {
        if let Some(language) = read_language(&mods_folder.join(to_path(name))) {
            if found.iter().all(|other| other.code != language.code) {
                found.push(language);
            }
        }
    }
    found
}

/// The mods in `<scripts>/mods`, in load order, and whether there is a `load_order.txt`: its list
/// first (enabled), then the other folders (off when the file exists; otherwise on unless named
/// `_` first, or mod.txt says `starts: off`, as the bundled mods' do). A folder named `.` first
/// is left out unless the file lists it, and a language's always.
pub fn read(scripts_folder: &Path) -> (Vec<Mod>, bool) {
    let folder = scripts_folder.join("mods");
    let mut folders = folders(&folder);
    folders.retain(|name| read_language(&folder.join(to_path(name))).is_none());
    let order = std::fs::read(folder.join("load_order.txt")).ok();
    let mut listed = BTreeSet::new();
    let mut mods = Vec::new();
    for line in order.as_deref().unwrap_or_default().split(|c| *c == b'\n').map(trim) {
        if line.first() != Some(&b'#') && folders.contains(line) && listed.insert(line) {
            mods.push(Mod { enabled: true, ..read_mod(&folder, line).0 });
        }
    }
    for name in folders.iter().filter(|name| !name.starts_with(b".") && !listed.contains(name.as_slice())) {
        let (found, starts_off) = read_mod(&folder, name);
        mods.push(Mod { enabled: order.is_none() && !name.starts_with(b"_") && !starts_off, ..found });
    }
    (mods, order.is_some())
}

/// Writes `<scripts>/mods/load_order.txt`, listing the enabled mods in order.
pub fn write(scripts_folder: &Path, mods: &[Mod]) -> io::Result<()> {
    let mut out = b"# Which mods load, in order; a later mod wins (docs/modding/enemy-scripts.md).\n\
                    # The launcher writes this file; a mod not listed here is not loaded.\n"
        .to_vec();
    for wanted in mods.iter().filter(|found| found.enabled) {
        out.extend_from_slice(&wanted.name);
        out.push(b'\n');
    }
    std::fs::write(scripts_folder.join("mods").join("load_order.txt"), out)
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A mod that is a language is in the language list and not on the Mods page.
    #[test]
    fn a_language_mod_is_no_mod_to_turn_on() {
        let scripts = std::env::temp_dir().join(format!("skies-languages-{}", std::process::id()));
        let add = |name: &str, text: &str| {
            let folder = scripts.join("mods").join(name);
            std::fs::create_dir_all(&folder).unwrap();
            std::fs::write(folder.join("mod.txt"), text).unwrap();
        };
        add("catala", "\u{feff}name: En català\r\nlanguage:  ca Català \r\n");
        add("copy", "language: ca Another");
        add("polski", "language : pl\n");
        add("wrong", "language: English please\n");
        add("_off", "language: xx Off\n");
        add("plain", "name: A mod\n");
        std::fs::write(scripts.join("mods/load_order.txt"), "catala\nplain\n").unwrap();
        let language = |code: &str, name: &str| Language { code: code.into(), name: name.into() };
        assert_eq!(languages(&scripts), [language("ca", "Català"), language("pl", "pl")]);
        let names: Vec<Vec<u8>> = read(&scripts).0.into_iter().map(|found| found.name).collect();
        assert_eq!(names, [b"plain".to_vec(), b"wrong".to_vec()]);
        std::fs::remove_dir_all(&scripts).unwrap();
    }
}
