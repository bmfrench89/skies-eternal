//! The choices kept between runs (`launcher.ini`), and the command line the game was given.

use crate::trim;
use std::collections::BTreeMap;
use std::io;
use std::path::Path;

/// What `launcher.ini` holds: ids and values. `Launcher::get` is an option's value, which is its
/// initial one until something is saved.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Settings {
    pub values: BTreeMap<Vec<u8>, Vec<u8>>,
}

impl Settings {
    pub fn set(&mut self, id: &str, value: impl Into<Vec<u8>>) {
        self.values.insert(id.into(), value.into());
    }

    /// Adds what a settings file says: `key = value` lines; `#` starts a comment. Unknown keys
    /// are kept, so an older build never drops a newer one's choices.
    pub fn read(&mut self, text: &[u8]) {
        for line in text.split(|c| *c == b'\n').map(trim) {
            if line.first() == Some(&b'#') {
                continue;
            }
            if let Some(equals) = line.iter().position(|c| *c == b'=') {
                self.values.insert(trim(&line[..equals]).into(), trim(&line[equals + 1..]).into());
            }
        }
        // Bloom had a "Glowing" (on) until 1.6.1, which was Subtle by another name.
        if self.values.get(&b"bloom"[..]).is_some_and(|value| value == b"on") {
            self.set("bloom", "subtle");
        }
    }

    pub fn load(&mut self, path: &Path) -> io::Result<()> {
        self.read(&std::fs::read(path)?);
        Ok(())
    }

    /// The settings file.
    pub fn text(&self) -> Vec<u8> {
        let mut out = b"# Skies Eternal launcher settings (docs/launcher.md). The launcher rewrites this file\n\
                        # each time it sets sail; each line is an option's id and its value.\n"
            .to_vec();
        for (key, value) in &self.values {
            out.extend_from_slice(key);
            out.extend_from_slice(b" = ");
            out.extend_from_slice(value);
            out.push(b'\n');
        }
        out
    }

    pub fn save(&self, path: &Path) -> io::Result<()> {
        std::fs::write(path, self.text())
    }
}

/// The command line given to the game, without the program's name.
#[derive(Clone, Debug, Default)]
pub struct BaseArgs {
    pub args: Vec<Vec<u8>>,
}

/// What follows `flag=` in the argument, when it is that flag with its value in one.
fn joined_value<'a>(arg: &'a [u8], flag: &str) -> Option<&'a [u8]> {
    arg.strip_prefix(flag.as_bytes())?.strip_prefix(b"=")
}

impl BaseArgs {
    /// Whether it has `--flag` or `--flag=...`.
    pub fn has(&self, flag: &str) -> bool {
        self.args.iter().any(|arg| arg == flag.as_bytes() || joined_value(arg, flag).is_some())
    }

    /// The value of `--flag v` or `--flag=v`; empty without one.
    pub fn value(&self, flag: &str) -> &[u8] {
        for (i, arg) in self.args.iter().enumerate() {
            if arg == flag.as_bytes() {
                if let Some(next) = self.args.get(i + 1) {
                    return next;
                }
            }
            if let Some(value) = joined_value(arg, flag) {
                return value;
            }
        }
        &[]
    }
}
