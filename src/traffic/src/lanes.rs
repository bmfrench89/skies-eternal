//! The lane file. A lane is a line that names it, then its waypoints, one to a line:
//!
//! ```text
//! lane pirate-isle-to-sailors-island trader ships=3 speed=1.2 hidden-by=1496
//!   1200 40 -300
//!   900 60 150
//! ```
//!
//! A ship on a lane sails to its far end, stays in port a while, and sails back. `loop` makes it
//! go round instead, never stopping. `wing=3` sends ships in threes,
//! `gap=40` that far apart. `hidden-by` is one
//! of the game's event flags: the lane's ships are gone while it is set. `#`
//! starts a comment.

use crate::path::{Path, Vec3};

/// `SKIES_TRAFFIC_*`, in its order.
pub const KINDS: [&str; 6] = ["trader", "valuan", "nasr", "nasr-guard", "ixataka", "yafutoma"];

/// The game caps every ship's step at 4 units a tick; its own traffic is far slower.
const TOP_SPEED: f32 = 4.0;
/// The game has 0x356 words of event flags (flags_clear_all).
const LAST_FLAG: u32 = 0x356 * 32 - 1;

pub struct Lane {
    pub name: String,
    pub kind: u32,
    pub ships: u32,
    pub wing: u32,
    pub gap: f32,
    pub speed: f32,
    pub hidden_by: Option<u32>,
    pub round: bool,
    pub path: Path,
}

struct Heading<'a> {
    line: usize,
    name: &'a str,
    kind: u32,
    ships: u32,
    wing: u32,
    gap: f32,
    speed: f32,
    hidden_by: Option<u32>,
    round: bool,
    waypoints: Vec<Vec3>,
}

fn number<T: std::str::FromStr + PartialOrd>(word: &str, low: T, high: T) -> Option<T> {
    word.parse().ok().filter(|n| *n >= low && *n <= high)
}

fn heading(line: usize, text: &str) -> Result<Heading<'_>, String> {
    let mut words = text.split_whitespace().skip(1);
    let name = words.next().ok_or("a lane needs a name")?;
    let kind = words.next().ok_or("a lane needs a kind of ship")?;
    let kind = KINDS
        .iter()
        .position(|k| *k == kind)
        .ok_or_else(|| format!("no kind of ship is called {kind} ({})", KINDS.join(", ")))? as u32;
    let mut lane =
        Heading { line, name, kind, ships: 1, wing: 1, gap: 22.0, speed: 1.0, hidden_by: None, round: false, waypoints: vec![] };
    for word in words {
        let (key, value) = word.split_once('=').unwrap_or((word, ""));
        let read = match key {
            "ships" => number(value, 1, 100).map(|n| lane.ships = n),
            "wing" => number(value, 1, 9).map(|n| lane.wing = n),
            "gap" => number(value, 10.0, 100.0).map(|n| lane.gap = n),
            "speed" => number(value, 0.1, TOP_SPEED).map(|n| lane.speed = n),
            "hidden-by" => number(value, 1, LAST_FLAG).map(|n| lane.hidden_by = Some(n)),
            "loop" if value.is_empty() => Some(lane.round = true),
            _ => None,
        };
        read.ok_or_else(|| format!("{word} is not something a lane takes"))?;
    }
    Ok(lane)
}

fn finish(lane: Heading) -> Result<Lane, String> {
    let least = if lane.round { 3 } else { 2 };
    let at = |why: String| format!("line {}: {}: {why}", lane.line, lane.name);
    if lane.waypoints.len() < least {
        return Err(at(format!("needs {least} waypoints or more")));
    }
    let ends = lane.round.then(|| [lane.waypoints[lane.waypoints.len() - 1], lane.waypoints[0]]);
    if lane.waypoints.windows(2).any(|p| p[0] == p[1]) || ends.is_some_and(|p| p[0] == p[1]) {
        return Err(at("the same waypoint twice in a row".into()));
    }
    Ok(Lane {
        name: lane.name.into(),
        kind: lane.kind,
        ships: lane.ships,
        wing: lane.wing,
        gap: lane.gap,
        speed: lane.speed,
        hidden_by: lane.hidden_by,
        round: lane.round,
        path: Path::new(&lane.waypoints, lane.round),
    })
}

pub fn read(text: &str) -> Result<Vec<Lane>, String> {
    let mut lanes: Vec<Lane> = vec![];
    let mut open: Option<Heading> = None;
    for (index, full) in text.lines().enumerate() {
        let line = index + 1;
        let text = full.split('#').next().unwrap_or("").trim();
        if text.is_empty() {
            continue;
        }
        if text.split_whitespace().next() == Some("lane") {
            if let Some(lane) = open.take() {
                lanes.push(finish(lane)?);
            }
            let next = heading(line, text).map_err(|why| format!("line {line}: {why}"))?;
            if lanes.iter().any(|l| l.name == next.name) {
                return Err(format!("line {line}: there is already a lane called {}", next.name));
            }
            open = Some(next);
            continue;
        }
        let numbers: Option<Vec<f32>> = text.split_whitespace().map(|w| number(w, -40000.0, 40000.0)).collect();
        match (&mut open, numbers.as_deref()) {
            (Some(lane), Some(&[x, y, z])) => lane.waypoints.push([x, y, z]),
            _ => return Err(format!("line {line}: expected a lane, or a waypoint's x, y and z")),
        }
    }
    if let Some(lane) = open {
        lanes.push(finish(lane)?);
    }
    Ok(lanes)
}
