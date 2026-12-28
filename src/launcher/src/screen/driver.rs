//! Does a launcher script's lines (`crate::script`) on the screen, as a player would: the drawing names
//! its controls as it goes (`Look::mark`), and the script's presses go through ImGui to the one named.

use super::rows::shown_value;
use super::Screen;
use crate::imgui::{Key, Point, Ui};
use crate::options::{Kind, SHOW_ALL_SCENES};
use crate::rules::Launcher;
use crate::script::{Expected, KeyName, Line, Step};
use std::cell::Cell;
use std::path::PathBuf;

/// How long a line may take, in seconds, before the script has failed.
const PATIENCE: f64 = 10.0;

/// The focus is put on Set Sail in the launcher's first second (`focus_sail`), and not taken from a script.
const SETTLED: f64 = 1.2;

/// Between two presses of a key: ImGui repeats one held longer than this.
const KEY_GAP: f64 = 0.1;

/// A control that the frame being drawn is searched for.
#[derive(Debug)]
pub struct Aim {
    /// As a line names it: "deck graphics", "set bloom subtle", "watch pyrynn", "sail".
    mark: String,
    /// To press it: a list scrolls until it is in sight.
    press: bool,
    seen: Cell<Option<Seen>>,
}

/// The control as it was drawn.
#[derive(Clone, Copy, Debug)]
struct Seen {
    /// Its middle, when it is in sight.
    place: Option<Point>,
    greyed: bool,
    focused: bool,
}

impl Aim {
    fn new(mark: String, press: bool) -> Aim {
        Aim { mark, press, seen: Cell::new(None) }
    }

    /// The last item drawn is this one.
    pub(super) fn pass(&self, ui: &Ui, kind: &str, name: &str) {
        let (first, rest) = self.mark.split_once(' ').unwrap_or((&self.mark, ""));
        if first == kind && rest == name {
            self.seen.set(Some(Seen {
                place: if self.press { ui.reach_item() } else { None },
                greyed: ui.disabled(),
                focused: ui.item_focused() && ui.nav_visible(),
            }));
        }
    }
}

/// What the program does for the script before the next frame.
#[derive(Debug)]
pub enum Turn {
    /// Draws it.
    Draw,
    /// `imgui::tap`.
    Tap(Point),
    /// `imgui::press_key`.
    Press(Key),
    /// Saves the next frame as a picture.
    Capture(PathBuf),
    /// Every line is done.
    Finished,
    /// A line could not be done: which, and why.
    Failed(String),
}

pub struct Driver {
    lines: Vec<Line>,
    /// The line being done, or their number.
    at: usize,
    /// When it began.
    since: Option<f64>,
    /// Where its control was in the last frame.
    place: Option<Point>,
    tapped: bool,
    keys: u32,
    /// Flags for the game started next.
    pub with: Vec<String>,
    /// For the log.
    pub said: Vec<String>,
}

impl Driver {
    /// `at`: how many of the lines were done before a cutscene started the program again.
    pub fn new(lines: Vec<Line>, at: usize) -> Driver {
        Driver { at: at.min(lines.len()), lines, since: None, place: None, tapped: false, keys: 0, with: vec![], said: vec![] }
    }

    /// How many of the lines are done.
    pub fn done(&self) -> usize {
        self.at
    }

    fn next(&mut self) {
        self.at += 1;
        (self.since, self.place, self.tapped, self.keys) = (None, None, false, 0);
        if self.at == self.lines.len() {
            self.said.push("every line is done".into());
        }
    }

    fn failed(&self, why: &str) -> Turn {
        let Line { number, text, .. } = &self.lines[self.at];
        Turn::Failed(format!("line {number}, \"{text}\": {why}"))
    }

    /// Whether the line being done may close the launcher: its press has been made. That line is done then.
    fn may_leave(&mut self) -> Result<(), String> {
        let Some(Line { number, text, step }) = self.lines.get(self.at) else {
            return Ok(());
        };
        let pressed = match step {
            Step::Sail | Step::Watch(_) | Step::Stay => self.tapped,
            Step::Key { times, .. } => self.keys == *times,
            _ => false,
        };
        if !pressed {
            return Err(format!("the launcher closed at line {number}, \"{text}\""));
        }
        self.next();
        Ok(())
    }

    /// The launcher has left for the game. What went wrong, unless the script was to do that.
    pub fn sailed(&mut self) -> Result<(), String> {
        self.may_leave()
    }

    /// The player's way out was taken, or the window closed: nothing can come after it.
    pub fn closed(&mut self) -> Result<(), String> {
        self.may_leave()?;
        match self.lines.get(self.at) {
            None => Ok(()),
            Some(Line { number, text, .. }) => Err(format!("the launcher closed before line {number}, \"{text}\"")),
        }
    }

    /// Before each frame. `ready`: Set Sail can be pressed.
    pub fn turn(&mut self, screen: &mut Screen, launcher: &Launcher, ready: bool) -> Turn {
        let seen = screen.aim.take().and_then(|aim| aim.seen.get());
        let now = screen.time;
        // Once Set Sail or Watch is pressed the launcher closes: what follows is for when it is back.
        if now < SETTLED || screen.sail_time.is_some() {
            return Turn::Draw;
        }
        let Some(line) = self.lines.get(self.at) else {
            return Turn::Finished;
        };
        let step = line.step.clone();
        let since = match self.since {
            Some(since) => since,
            None => {
                self.said.push(format!("line {}: {}", line.number, line.text));
                self.since = Some(now);
                now
            }
        };
        let late = now - since > PATIENCE;
        match step {
            Step::Wait(seconds) => {
                if now - since >= seconds {
                    self.next();
                }
                Turn::Draw
            }
            Step::Capture(path) => {
                self.next();
                Turn::Capture(path)
            }
            Step::With(flags) => {
                self.with.extend(flags);
                self.next();
                Turn::Draw
            }
            Step::Key { key, times } => {
                if now - since < f64::from(self.keys) * KEY_GAP {
                    return Turn::Draw;
                }
                if self.keys == times {
                    self.next(); // the last one has been seen
                    return Turn::Draw;
                }
                self.keys += 1;
                Turn::Press(match key {
                    KeyName::Up => Key::Up,
                    KeyName::Down => Key::Down,
                    KeyName::Left => Key::Left,
                    KeyName::Right => Key::Right,
                    KeyName::Enter => Key::Enter,
                    KeyName::Escape => Key::Escape,
                })
            }
            Step::Expect(expected) => {
                let (holds, instead) = match &expected {
                    Expected::Deck(deck) => (screen.deck == *deck, format!("it is on {}", screen.deck.id())),
                    Expected::Ready => (ready, "Set Sail is greyed".into()),
                    Expected::Set { id, value } => match value_of(screen, launcher, id) {
                        Ok(is) => (is == value.as_bytes(), format!("it is \"{}\"", String::from_utf8_lossy(is))),
                        Err(why) => return self.failed(&why),
                    },
                    Expected::Focus(mark) => {
                        screen.aim = Some(Aim::new(mark.clone(), false));
                        let instead = if seen.is_some() { "the focus is elsewhere" } else { "nothing of that name is there" };
                        (seen.is_some_and(|seen| seen.focused), instead.into())
                    }
                };
                if holds {
                    self.next();
                } else if late {
                    return self.failed(&instead);
                }
                Turn::Draw
            }
            Step::Deck(deck) => {
                let there = screen.deck == deck;
                self.press(screen, format!("deck {}", deck.id()), seen, there, late)
            }
            Step::Set { id, value } => {
                let is = match value_of(screen, launcher, &id) {
                    Ok(is) => is == value.as_bytes(),
                    Err(why) => return self.failed(&why),
                };
                // A switch has one place to press, and each choice its own.
                let mark = match launcher.find(&id) {
                    Some(option) if option.kind == Kind::Choice => format!("set {id} {value}"),
                    _ => format!("set {id}"),
                };
                self.press(screen, mark, seen, is, late)
            }
            Step::Watch(id) => {
                if !screen.scenes.iter().any(|scene| scene.id == id) {
                    return self.failed("no such scene");
                }
                self.press(screen, format!("watch {id}"), seen, false, late)
            }
            Step::Sail => self.press(screen, "sail".into(), seen, false, late),
            Step::Stay => self.press(screen, "stay".into(), seen, false, late),
        }
    }

    /// Presses the control once it is in sight and has stopped moving, then waits for what it does.
    fn press(&mut self, screen: &mut Screen, mark: String, seen: Option<Seen>, there: bool, late: bool) -> Turn {
        if there {
            self.next();
            return Turn::Draw;
        }
        if late {
            return self.failed(match seen {
                _ if self.tapped => "it was pressed, and nothing came of it",
                None => "it isn't on this page",
                Some(Seen { greyed: true, .. }) => "it is greyed",
                Some(_) => "it can't be reached",
            });
        }
        if self.tapped {
            return Turn::Draw;
        }
        let place = seen.filter(|seen| !seen.greyed).and_then(|seen| seen.place);
        let still = place.is_some() && place == self.place;
        self.place = place;
        if let (true, Some(place)) = (still, place) {
            self.tapped = true;
            return Turn::Tap(place);
        }
        screen.aim = Some(Aim::new(mark, true));
        Turn::Draw
    }
}

/// A setting as its row shows it.
fn value_of<'a>(screen: &'a Screen, launcher: &'a Launcher, id: &str) -> Result<&'a [u8], String> {
    if let Some(option) = launcher.find(id) {
        return match option.kind {
            Kind::Toggle | Kind::Choice => Ok(shown_value(launcher, screen, option)),
            Kind::File | Kind::Folder => Err("a file is given on the command line, not by a script".into()),
        };
    }
    let saved = screen.settings.values.get(id.as_bytes()).map(Vec::as_slice);
    // Two switches that are no option of the table: the cutscenes', off until it is pressed, and the one
    // beside a file, on until it is.
    if id == SHOW_ALL_SCENES {
        Ok(saved.unwrap_or(b"off"))
    } else if id.strip_suffix(".use").is_some_and(|file| launcher.find(file).is_some()) {
        Ok(saved.unwrap_or(b"on"))
    } else {
        Err("no such setting".into())
    }
}
