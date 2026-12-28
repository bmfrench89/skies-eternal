use super::*;
use crate::lanes::KINDS;

const TWO_PORTS: &str = "
# there and back, over the seam at x = 8400
lane east trader ships=3 speed=1.6
  7600 20 100
  8300 60 300
  9200 -10 -200
lane guard nasr-guard ships=1 wing=3 speed=2 loop hidden-by=1481
  0 0 0
  800 50 0
  800 0 700
  0 0 700
";

fn near_all(t: &Traffic, ticks: f64) -> Vec<Ship> {
    t.near(ticks, [8300.0, 0.0, 0.0], 1e6, |_| 0.0)
}

fn step(a: &Ship, b: &Ship) -> f32 {
    let d = [shortest(a.x, b.x, WORLD[0]), b.y - a.y, shortest(a.z, b.z, WORLD[1])];
    (d[0] * d[0] + d[1] * d[1] + d[2] * d[2]).sqrt()
}

fn turn(a: i32, b: i32) -> i32 {
    ((b - a) as i16 as i32).abs()
}

#[test]
fn the_built_in_lanes_read() {
    let t = Traffic::new(include_str!("../lanes.txt"), 1.0).unwrap();
    assert!(t.count() > 0);
}

/// How far the hull of a kind's largest model reaches from its middle.
const REACH: [f32; 6] = [6.6, 7.8, 5.4, 17.8, 5.8, 6.8];

#[test]
fn ships_do_not_run_into_one_another() {
    let t = Traffic::new(include_str!("../lanes.txt"), 3.0).unwrap();
    for tick in (0..60000).step_by(10) {
        let ships: Vec<Ship> = near_all(&t, tick as f64).into_iter().filter(|s| s.presence > 0.3).collect();
        for (i, a) in ships.iter().enumerate() {
            for b in &ships[i + 1..] {
                let room = REACH[a.kind as usize] + REACH[b.kind as usize];
                assert!(step(a, b) > room, "tick {tick}: {a:?} and {b:?}");
            }
        }
    }
}

#[test]
fn ships_never_jump_or_snap_round() {
    let t = Traffic::new(TWO_PORTS, 2.0).unwrap();
    let mut before = near_all(&t, 0.0);
    let (mut seen, mut arrivals) = (0, 0);
    for tick in 1..12000 {
        let now = near_all(&t, tick as f64);
        for ship in &now {
            match before.iter().find(|b| b.part == ship.part) {
                Some(b) => {
                    seen += 1;
                    // Outside of a bend a ship covers a little more than its lane does.
                    assert!(step(b, ship) < 2.0 * 1.12 * 1.5, "tick {tick}: {b:?} to {ship:?}");
                    assert!(turn(b.heading, ship.heading) < 600, "tick {tick}: {b:?} to {ship:?}");
                    assert!(turn(b.bank, ship.bank) < 600, "tick {tick}: {b:?} to {ship:?}");
                    assert!((b.presence - ship.presence).abs() < 0.05);
                }
                None => {
                    arrivals += 1;
                    assert!(ship.presence < 0.05, "tick {tick}: {ship:?} came from nowhere");
                }
            }
        }
        for b in &before {
            assert!(b.presence < 0.05 || now.iter().any(|s| s.part == b.part), "tick {tick}: {b:?} vanished");
        }
        before = now;
    }
    assert!(seen > 30000 && arrivals > 5, "{seen} seen, {arrivals} arrivals");
}

#[test]
fn a_ship_faces_the_way_it_goes() {
    let t = Traffic::new(TWO_PORTS, 1.0).unwrap();
    for tick in (0..9000).step_by(37) {
        let (a, b) = (near_all(&t, tick as f64), near_all(&t, tick as f64 + 1.0));
        for s in &a {
            let Some(n) = b.iter().find(|n| n.part == s.part).filter(|n| step(s, n) > 0.5) else { continue };
            let went = 0x4000 - (shortest(s.z, n.z, WORLD[1]).atan2(shortest(s.x, n.x, WORLD[0])) * TURN) as i32;
            assert!(turn(went, s.heading) < 2000, "tick {tick}: went {went}, {s:?}");
        }
    }
}

#[test]
fn ships_passing_keep_to_their_right() {
    let t = Traffic::new("lane a trader ships=1\n 0 0 0\n 4000 0 0", 1.0).unwrap();
    let (mut out, mut home) = (None, None);
    for tick in 0..20000 {
        for s in t.near(tick as f64, [2000.0, 0.0, 0.0], 500.0, |_| 0.0) {
            *if s.part == 1 { &mut out } else { &mut home } = Some(s);
        }
    }
    let (out, home) = (out.unwrap(), home.unwrap());
    assert!(out.z > 10.0 && home.z < -10.0, "{out:?} {home:?}");
    // Half a turn, give or take the last bit of the platform's atan2.
    assert!(turn(out.heading, home.heading) >= 0x7FFE);
}

#[test]
fn near_goes_the_short_way_round() {
    let t = Traffic::new("lane a trader loop\n 8300 0 7100\n 8500 0 7100\n 8500 0 7300\n 8300 0 7300", 1.0).unwrap();
    let from_the_other_side = t.near(0.0, [-8390.0, 0.0, -7190.0], 400.0, |_| 0.0);
    assert_eq!(from_the_other_side.len(), 1);
    let s = &from_the_other_side[0];
    assert!((s.x + 8390.0).hypot(s.z + 7190.0) <= 400.0, "{s:?}");
    assert!(t.near(0.0, [0.0, 0.0, 0.0], 1000.0, |_| 0.0).is_empty());
}

#[test]
fn density_scales_the_lanes() {
    let t = Traffic::new(TWO_PORTS, 1.0).unwrap();
    assert_eq!(t.count(), 6);
    assert_eq!(Traffic::new(TWO_PORTS, 2.0).unwrap().count(), 12);
    assert_eq!(Traffic::new(TWO_PORTS, 0.01).unwrap().count(), 4);
    assert_eq!(Traffic::new(TWO_PORTS, 0.0).unwrap().count(), 0);
}

#[test]
fn a_bad_file_says_where() {
    let why = |text| Traffic::new(text, 1.0).err().unwrap();
    assert!(why("lane a trader\n 0 0 0").starts_with("line 1: a: needs 2 waypoints"));
    assert!(why("lane a trader loop\n 0 0 0\n 9 0 0").contains("needs 3"));
    assert!(why("\nlane a whale\n").starts_with("line 2: no kind of ship is called whale"));
    assert!(why("lane a trader speed=9\n").contains("speed=9"));
    assert!(why("lane a trader hidden-by=soon\n").contains("hidden-by=soon"));
    assert!(why("lane a trader hidden-by=99999\n").contains("hidden-by=99999"));
    assert!(why("0 0 0").starts_with("line 1: expected a lane"));
    assert!(why("lane a trader\n 0 0\n").starts_with("line 2:"));
    assert!(why("lane a trader\n 0 nan 0\n").starts_with("line 2:"));
    assert!(why("lane a trader\n 1 0 0\n 1 0 0").contains("twice"));
    assert!(why("lane a trader\n 0 0 0\n 9 0 0\nlane a trader").contains("already"));
}

#[test]
fn a_flag_hides_its_lanes_and_no_others() {
    let t = Traffic::new(TWO_PORTS, 1.0).unwrap();
    let guard = |hidden: f32| -> Vec<Ship> {
        let ships = t.near(500.0, [8300.0, 0.0, 0.0], 1e6, |flag| {
            assert_eq!(flag, 1481, "only a lane's own flag is asked about");
            hidden
        });
        ships.into_iter().filter(|s| s.kind == 3).collect()
    };
    let others = |hidden: f32| {
        t.near(500.0, [8300.0, 0.0, 0.0], 1e6, |_| hidden).into_iter().filter(|s| s.kind != 3).collect::<Vec<_>>()
    };
    let shown = guard(0.0);
    assert_eq!(shown.len(), 3);
    assert!(guard(1.0).is_empty());
    assert_eq!(others(0.0), others(1.0));
    // On the way out they fade where they are.
    for (a, b) in shown.iter().zip(guard(0.75)) {
        assert_eq!((a.part, a.x, a.z), (b.part, b.x, b.z));
        assert!((b.presence - 0.25 * a.presence).abs() < 1e-6);
    }
}

#[test]
fn the_built_in_lanes_follow_the_story() {
    let t = Traffic::new(include_str!("../lanes.txt"), 1.0).unwrap();
    for lane in &t.lanes {
        match KINDS[lane.kind as usize] {
            "ixataka" => assert!(matches!(lane.hidden_by, Some(1496 | 1498)), "{}", lane.name),
            "nasr-guard" => assert_eq!(lane.hidden_by, Some(1481), "{}", lane.name),
            _ => assert_eq!(lane.hidden_by, None, "{}", lane.name),
        }
    }
}
