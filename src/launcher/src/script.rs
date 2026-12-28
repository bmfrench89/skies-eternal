//! A launcher script (`--launcher-script`, docs/launcher.md, "A script"): what the launcher does by
//! itself, a line at a time, so that a test needs no mouse or keyboard. `screen/driver.rs` does the lines.

use crate::options::Deck;
use std::path::PathBuf;

#[derive(Clone, Debug, PartialEq)]
pub enum Step {
    /// Presses a section's row.
    Deck(Deck),
    /// Presses a setting's switch, or one of its choices, unless it has that value.
    Set { id: String, value: String },
    /// Presses a cutscene's Watch.
    Watch(String),
    /// Presses Set Sail.
    Sail,
    /// Presses Stay ashore.
    Stay,
    /// Presses a key, this many times.
    Key { key: KeyName, times: u32 },
    /// Seconds.
    Wait(f64),
    Expect(Expected),
    /// Saves a picture of the window.
    Capture(PathBuf),
    /// Flags for the next game started, after the ones given.
    With(Vec<String>),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum KeyName {
    Up,
    Down,
    Left,
    Right,
    Enter,
    Escape,
}

#[derive(Clone, Debug, PartialEq)]
pub enum Expected {
    Deck(Deck),
    Set { id: String, value: String },
    /// Set Sail can be pressed: the disc is there and opens.
    Ready,
    /// The keyboard's focus is on this control, named as the line that presses it is.
    Focus(String),
}

#[derive(Clone, Debug, PartialEq)]
pub struct Line {
    /// From 1.
    pub number: usize,
    pub text: String,
    pub step: Step,
}

fn deck(name: &str) -> Result<Deck, String> {
    Deck::ALL.into_iter().find(|deck| deck.id() == name).ok_or_else(|| {
        let names: Vec<_> = Deck::ALL.iter().map(|deck| deck.id()).collect();
        format!("no section \"{name}\": they are {}", names.join(", "))
    })
}

fn setting(words: &str) -> Result<(String, String), String> {
    match words.split_once(' ') {
        Some((id, value)) => Ok((id.into(), value.trim().into())),
        None => Err("a setting and its value are needed".into()),
    }
}

fn key(name: &str) -> Result<KeyName, String> {
    Ok(match name {
        "up" => KeyName::Up,
        "down" => KeyName::Down,
        "left" => KeyName::Left,
        "right" => KeyName::Right,
        "enter" => KeyName::Enter,
        "escape" => KeyName::Escape,
        _ => return Err(format!("no key \"{name}\": they are up, down, left, right, enter, escape")),
    })
}

fn step(line: &str) -> Result<Step, String> {
    let (what, rest) = line.split_once(' ').map_or((line, ""), |(what, rest)| (what, rest.trim()));
    if rest.is_empty() != matches!(what, "sail" | "stay") {
        return Err(if rest.is_empty() { "the rest of the line is missing" } else { "nothing goes after it" }.into());
    }
    Ok(match what {
        "deck" => Step::Deck(deck(rest)?),
        "set" => {
            let (id, value) = setting(rest)?;
            Step::Set { id, value }
        }
        "watch" => Step::Watch(rest.into()),
        "sail" => Step::Sail,
        "stay" => Step::Stay,
        "key" => {
            let (name, times) = rest.split_once(' ').unwrap_or((rest, "1"));
            let times = times.trim().parse().map_err(|_| "how many times is a number")?;
            Step::Key { key: key(name)?, times }
        }
        "wait" => match rest.parse() {
            Ok(seconds) if (0.0..=600.0).contains(&seconds) => Step::Wait(seconds),
            _ => return Err("it waits 0 to 600 seconds".into()),
        },
        "expect" => Step::Expect(match rest.split_once(' ') {
            None if rest == "ready" => Expected::Ready,
            Some(("deck", name)) => Expected::Deck(deck(name.trim())?),
            Some(("focus", mark)) => Expected::Focus(mark.trim().into()),
            Some(("set", words)) => {
                let (id, value) = setting(words.trim())?;
                Expected::Set { id, value }
            }
            _ => return Err("it expects ready, deck, set or focus".into()),
        }),
        "capture" => Step::Capture(rest.into()),
        "with" => Step::With(rest.split_whitespace().map(Into::into).collect()),
        _ => return Err(format!("no such line: \"{what}\"")),
    })
}

/// The script's lines, without the empty ones and the comments (`#`); or what is wrong with it.
pub fn read(text: &str) -> Result<Vec<Line>, String> {
    let lines = text.lines().enumerate().map(|(i, line)| (i + 1, line.trim()));
    lines
        .filter(|(_, line)| !line.is_empty() && !line.starts_with('#'))
        .map(|(number, line)| match step(line) {
            Ok(step) => Ok(Line { number, text: line.into(), step }),
            Err(why) => Err(format!("line {number}, \"{line}\": {why}")),
        })
        .collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_script_is_read_line_by_line() {
        let text = "# back from a scene\n\ndeck cutscenes\n  set launcher.all_scenes on\nwith --press 60:A,90:A --mute\n\
                    watch pyrynn\nexpect deck cutscenes\nexpect focus deck cutscenes\nkey down 3\nwait 0.5\n\
                    capture My Pictures/page.png\nstay\n";
        let lines = read(text).unwrap();
        assert_eq!(lines[0], Line { number: 3, text: "deck cutscenes".into(), step: Step::Deck(Deck::Cutscenes) });
        let steps: Vec<Step> = lines.into_iter().skip(1).map(|line| line.step).collect();
        assert_eq!(
            steps,
            [
                Step::Set { id: "launcher.all_scenes".into(), value: "on".into() },
                Step::With(["--press", "60:A,90:A", "--mute"].map(Into::into).into()),
                Step::Watch("pyrynn".into()),
                Step::Expect(Expected::Deck(Deck::Cutscenes)),
                Step::Expect(Expected::Focus("deck cutscenes".into())),
                Step::Key { key: KeyName::Down, times: 3 },
                Step::Wait(0.5),
                Step::Capture("My Pictures/page.png".into()),
                Step::Stay,
            ]
        );
    }

    #[test]
    fn a_wrong_line_is_named() {
        for (text, why) in [
            ("sail\ndeck cutscene", "line 2, \"deck cutscene\": no section"),
            ("set widescreen", "a setting and its value"),
            ("wait soon", "0 to 600"),
            ("wait nan", "0 to 600"),
            ("sail now", "nothing goes after it"),
            ("watch", "missing"),
            ("key tab", "no key"),
            ("expect wind", "it expects"),
            ("click 10 10", "no such line"),
        ] {
            let said = read(text).unwrap_err();
            assert!(said.contains(why), "{text}: {said}");
        }
    }
}
