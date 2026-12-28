//! Ship traffic for the world map: ships that sail lanes between ports.
//!
//! Where every ship is follows from the clock alone. So there is nothing to save but the clock, a
//! recording plays back the same, and a ship out of sight costs nothing to keep.
//! the development notes.

mod ffi;
mod lanes;
mod path;

pub use ffi::Ship;
use lanes::Lane;
use path::Vec3;

/// The world wraps: x every 16,800 units, z every 14,400.
const WORLD: [f32; 2] = [16800.0, 14400.0];
/// Ships keep to the right of their lane by this much, so those coming the other way pass.
const KEEP_RIGHT: f32 = 22.0;
/// How far a ship strays from that line, to either side and up or down, so no two share one.
const STRAY: [f32; 2] = [9.0, 8.0];
/// A wing's rows on a loop are this many of its lane's gaps apart, and its sides one.
const ROWS: f32 = 1.2;
/// On a lane between ports it keeps to its own side in single file, this many gaps apart: they close
/// up as the ships slow down for port.
const FILE: f32 = 2.5;
/// A ship gathers way, and loses it, over this distance.
const RUN_UP: f32 = 90.0;
/// ... and fades in and out over this one, at the port.
const PORT_EDGE: f32 = 60.0;
/// Ticks in port, least and most (30 a second), the same for all of a lane's ships.
const IN_PORT: [f32; 2] = [450.0, 1800.0];
/// Radians of bank for each radian the lane turns in `TURN_SPAN` units, and the most.
const BANK: f32 = 0.8;
const TURN_SPAN: f32 = 30.0;
const MOST_BANK: f32 = 0.45;
const MOST_PITCH: f32 = 0.35;
/// `SkiesTrafficShip`'s angles: 65536 to a turn.
const TURN: f32 = 65536.0 / std::f32::consts::TAU;

/// What sets one ship of a lane apart from the others.
struct Vessel {
    lane: usize,
    /// Ticks for the whole round: there, in port, back, in port.
    cycle: f64,
    /// Where in its round it is at tick 0.
    phase: f64,
    speed: f32,
    /// To the right of the lane and up from it.
    aside: f32,
    lift: f32,
}

pub struct Traffic {
    lanes: Vec<Lane>,
    vessels: Vec<Vessel>,
}

/// A number from 0 to 1 that is always the same for the same ship and `use_`.
fn chance(lane: usize, ship: u32, use_: u32) -> f32 {
    let mut h = (lane as u64) << 40 | (ship as u64) << 8 | use_ as u64;
    // splitmix64
    h = h.wrapping_add(0x9E37_79B9_7F4A_7C15);
    h = (h ^ (h >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    h = (h ^ (h >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    ((h ^ (h >> 31)) >> 40) as f32 / (1u64 << 24) as f32
}

fn between(range: [f32; 2], part: f32) -> f32 {
    range[0] + (range[1] - range[0]) * part
}

/// Ticks to sail `length` from rest to rest at `speed`.
fn sailing_time(length: f32, speed: f32) -> f32 {
    let run_up = RUN_UP.min(length / 2.0);
    // Over the run-up the average speed is half the full one.
    (length + 2.0 * run_up) / speed
}

/// How far a ship has come `ticks` after it left.
fn sailed(length: f32, speed: f32, ticks: f32) -> f32 {
    let run_up = RUN_UP.min(length / 2.0);
    let gathering = 2.0 * run_up / speed;
    let left = sailing_time(length, speed) - ticks;
    let from_rest = |t: f32| speed * t * t / (2.0 * gathering);
    if ticks < gathering {
        from_rest(ticks.max(0.0))
    } else if left < gathering {
        length - from_rest(left.max(0.0))
    } else {
        run_up + speed * (ticks - gathering)
    }
}

/// The shortest way from `from` to `to` on an axis that wraps.
fn shortest(from: f32, to: f32, around: f32) -> f32 {
    let d = (to - from).rem_euclid(around);
    if d > around / 2.0 {
        d - around
    } else {
        d
    }
}

fn wrap_angle(a: f32) -> f32 {
    shortest(0.0, a, std::f32::consts::TAU)
}

impl Traffic {
    pub fn new(text: &str, density: f32) -> Result<Traffic, String> {
        let lanes = lanes::read(text)?;
        let mut vessels = vec![];
        for (index, lane) in lanes.iter().enumerate() {
            let groups = ((lane.ships as f32 * density).round() as u32).max((density > 0.0) as u32);
            // A lane's ships all keep one speed and one time in port, so none runs into the next.
            let speed = lane.speed;
            let length = lane.path.length();
            let cycle = if lane.round {
                length / speed
            } else {
                2.0 * (sailing_time(length, speed) + between(IN_PORT, chance(index, 0, 1)))
            } as f64;
            let middle = if lane.round { 0.0 } else { KEEP_RIGHT }; // nobody comes the other way on a loop
            for group in 0..groups {
                // Spread along the lane, not quite evenly.
                let share = (group as f32 + 0.5 * chance(index, group, 2)) / groups as f32;
                for ship in 0..lane.wing {
                    let side = if ship % 2 == 0 { 1.0 } else { -1.0 };
                    let row = ship.div_ceil(2) as f32;
                    let (behind, beside) = if lane.round {
                        (row * ROWS * lane.gap, side * row * lane.gap)
                    } else {
                        (ship as f32 * FILE * lane.gap, 0.0)
                    };
                    vessels.push(Vessel {
                        lane: index,
                        cycle,
                        phase: share as f64 * cycle - (behind / speed) as f64,
                        speed,
                        aside: middle + STRAY[0] * (2.0 * chance(index, group, 3) - 1.0) + beside,
                        lift: STRAY[1] * (2.0 * chance(index, group, 4) - 1.0),
                    });
                }
            }
        }
        // Each ship uses two numbers of the 65,535 (see `ship`).
        if vessels.len() > 32767 {
            return Err(format!("{} ships are too many", vessels.len()));
        }
        Ok(Traffic { lanes, vessels })
    }

    pub fn count(&self) -> usize {
        self.vessels.len()
    }

    /// Where ship `index` is, or nothing while it is in port.
    fn ship(&self, index: usize, ticks: f64) -> Option<Ship> {
        let vessel = &self.vessels[index];
        let lane = &self.lanes[vessel.lane];
        let path = &lane.path;
        let length = path.length();
        let time = (ticks + vessel.phase).rem_euclid(vessel.cycle);
        let (along, back, presence) = if lane.round {
            (time as f32 * vessel.speed, false, 1.0)
        } else {
            let back = time >= vessel.cycle / 2.0;
            let time = if back { time - vessel.cycle / 2.0 } else { time } as f32;
            if time >= sailing_time(length, vessel.speed) {
                return None;
            }
            let along = sailed(length, vessel.speed, time);
            (along, back, (along.min(length - along) / PORT_EDGE).clamp(0.0, 1.0))
        };
        // The course at a distance sailed: the lane's own, or the other way on the way back.
        let course = |along: f32| -> Vec3 {
            if back {
                path.direction(length - along).map(|c| -c)
            } else {
                path.direction(along)
            }
        };
        let heading_of = |v: Vec3| v[2].atan2(v[0]);
        let at = path.point(if back { length - along } else { along });
        let way = course(along);
        let heading = heading_of(way);
        let (sin, cos) = heading.sin_cos();
        let turning = wrap_angle(
            heading_of(course(along + TURN_SPAN / 2.0)) - heading_of(course(along - TURN_SPAN / 2.0)),
        );
        Some(Ship {
            // A new number for each way, so that a ship back from port is not taken for the one that
            // sailed in, somewhere else.
            part: 1 + 2 * index as u32 + back as u32,
            kind: lane.kind,
            vessel: index as u32,
            // y is up and the axes are right-handed, so the right of (cos, sin) is this.
            x: at[0] - sin * vessel.aside,
            y: at[1] + vessel.lift,
            z: at[2] + cos * vessel.aside,
            pitch: (-way[1].asin().clamp(-MOST_PITCH, MOST_PITCH) * TURN) as i32,
            heading: 0x4000 - (heading * TURN) as i32,
            bank: (-(turning * BANK).clamp(-MOST_BANK, MOST_BANK) * TURN) as i32,
            presence,
        })
    }

    /// The ships within `range` of `centre`, nearest first, each at its copy nearest the centre.
    /// `hidden` says how far a flag has its lanes' ships gone: 0 not at all, 1 altogether.
    pub fn near(&self, ticks: f64, centre: Vec3, range: f32, hidden: impl Fn(u32) -> f32) -> Vec<Ship> {
        let shown: Vec<f32> =
            self.lanes.iter().map(|lane| 1.0 - lane.hidden_by.map_or(0.0, &hidden).clamp(0.0, 1.0)).collect();
        let mut found: Vec<(f32, Ship)> = (0..self.vessels.len())
            .filter(|&i| shown[self.vessels[i].lane] > 0.0)
            .filter_map(|i| {
                let mut ship = self.ship(i, ticks)?;
                ship.presence *= shown[self.vessels[i].lane];
                let dx = shortest(centre[0], ship.x, WORLD[0]);
                let dz = shortest(centre[2], ship.z, WORLD[1]);
                let distance = dx.hypot(dz);
                ship.x = centre[0] + dx;
                ship.z = centre[2] + dz;
                (distance <= range && ship.presence > 0.0).then_some((distance, ship))
            })
            .collect();
        found.sort_by(|a, b| a.0.total_cmp(&b.0).then(a.1.part.cmp(&b.1.part)));
        found.into_iter().map(|(_, ship)| ship).collect()
    }
}

#[cfg(test)]
mod tests;
