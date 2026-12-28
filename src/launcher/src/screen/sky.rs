//! The animated sky behind the launcher, the ship crossing it, and the marks beside the decks'
//! names. The sky is gradients, the clouds and the cloud sea are circles, the ship and the islands
//! are polygons: nothing here is a picture.

use super::look::{Scale, DECK_LOOKS};
use crate::imgui::{at, rgb, rgba, Colour, DrawList, Point};
use crate::options::Deck;
use std::f32::consts::PI;

/// Each cloud's circles.
const CLOUD_PUFFS: usize = 6;
/// An island's jagged underside.
const ISLAND_TEETH: usize = 7;

/// A cheap repeatable noise, 0 to 1, for placing things.
fn hash(n: i32) -> f32 {
    let x = (n as u32).wrapping_mul(747_796_405).wrapping_add(2_891_336_453);
    let x = ((x >> ((x >> 28) + 4)) ^ x).wrapping_mul(277_803_737);
    let x = (x >> 22) ^ x;
    (x & 0xFF_FFFF) as f32 / 0xFF_FFFF as f32
}

/// `sin` of a time in seconds, which is kept in double so a launcher left open stays smooth.
fn wave(phase: f64) -> f32 {
    phase.sin() as f32
}

/// A cloud: a few overlapping circles, a soft blue underside first.
fn cloud(list: DrawList, c: Point, scale: f32, alpha: f32, seed: i32, night: f32) {
    // Dark clouds show each circle's edge where they are thin, so they are thicker at night.
    let alpha = alpha + (1.0 - alpha) * 0.85 * night;
    let under = rgba(170, 196, 232, alpha * 0.85).mix(rgba(22, 40, 82, alpha * 0.85), night);
    let top = rgba(255, 255, 255, alpha).mix(rgba(48, 74, 126, alpha), night);
    let puffs: [(Point, f32); CLOUD_PUFFS] = std::array::from_fn(|i| {
        let along = i as f32 / (CLOUD_PUFFS - 1) as f32 - 0.5;
        let i = i as i32;
        let r = scale * (22.0 + 18.0 * hash(seed * 31 + i)) * (1.0 - along.abs() * 0.9);
        (at(c.x + along * scale * 120.0, c.y - r * 0.35 + hash(seed * 17 + i) * scale * 6.0), r)
    });
    for (p, r) in puffs {
        list.fill_circle(at(p.x, p.y + r * 0.28), r, under, 40);
    }
    for (p, r) in puffs {
        list.fill_circle(p, r, top, 40);
    }
}

/// A floating island: a grassy cap over a jagged rock that tapers to a point.
fn island(list: DrawList, c: Point, w: f32, seed: i32, night: f32) {
    let rock = rgba(128, 150, 196, 0.55).mix(rgba(38, 54, 100, 0.9), night);
    let grass = rgba(126, 170, 160, 0.55).mix(rgba(48, 78, 110, 0.9), night);
    let points: [Point; ISLAND_TEETH + 2] = std::array::from_fn(|i| {
        if i == 0 {
            return at(c.x - w * 0.5, c.y);
        } else if i > ISLAND_TEETH {
            return at(c.x + w * 0.5, c.y);
        }
        let along = i as f32 / (ISLAND_TEETH + 1) as f32;
        let tooth = i as i32;
        let depth = (along * PI).sin() * w * (0.45 + 0.25 * hash(seed + tooth));
        at(c.x - w * 0.5 + along * w + (hash(seed * 7 + tooth) - 0.5) * w * 0.05, c.y + depth)
    });
    list.fill_concave(&points, rock);
    list.fill_rect(at(c.x - w * 0.52, c.y - w * 0.06), at(c.x + w * 0.52, c.y + w * 0.03), grass, w * 0.05);
    // A tree or two.
    for i in 0..2 {
        let x = c.x + (hash(seed * 13 + i) - 0.5) * w * 0.7;
        let r = w * (0.06 + 0.04 * hash(seed * 3 + i));
        list.fill_circle(at(x, c.y - w * 0.06 - r * 0.8), r, grass, 16);
    }
    // At night someone is home: a few lit windows along the edge.
    if night > 0.0 {
        for i in 0..3 {
            let place = at(c.x + (hash(seed * 41 + i) - 0.5) * w * 0.8, c.y - w * 0.015);
            list.fill_circle(place, w * 0.030, LAMP.fade(night * 0.25), 12);
            list.fill_circle(place, w * 0.012, LAMP.fade(night), 8);
        }
    }
}

/// How the ship is drawn: `spin` turns the propeller, `flap` the pennant.
struct Pose {
    at: Point,
    scale: f32,
    tilt: f32,
    spin: f32,
    flap: f32,
    night: f32,
}

/// The ship, about 120 pixels long at scale 1, bow to the right. The Android app icon is this ship
/// at these coordinates (tools/android/app_icon.py): change one, change the other.
fn ship(list: DrawList, pose: &Pose) {
    let scale = pose.scale;
    let (sin, cos) = (pose.tilt.sin(), pose.tilt.cos());
    let p = |x: f32, y: f32| at(pose.at.x + (x * cos - y * sin) * scale, pose.at.y + (x * sin + y * cos) * scale);
    // By moonlight every colour is a little darker and bluer.
    let night = pose.night;
    let lit = |colour: Colour| colour.mix(rgb(34, 52, 104).fade(colour.parts()[3]), night * 0.38);
    let wood = lit(rgb(122, 74, 42));
    let dark = lit(rgb(84, 52, 30));
    let trim = lit(rgb(236, 186, 74));
    let sail = lit(rgb(255, 246, 222));
    let sail_shade = lit(rgb(226, 214, 190));

    // The wing under the hull, behind it.
    list.fill_convex(&[p(-6.0, 8.0), p(-46.0, 26.0), p(-30.0, 28.0), p(18.0, 12.0)], lit(rgba(214, 160, 64, 0.9)));
    // Masts.
    list.line(p(2.0, 0.0), p(2.0, -50.0), dark, 3.0 * scale);
    list.line(p(-26.0, 0.0), p(-26.0, -30.0), dark, 2.5 * scale);
    // Sails, bellied forward.
    list.fill_convex(&[p(5.0, -48.0), p(34.0, -43.0), p(38.0, -24.0), p(33.0, -7.0), p(5.0, -5.0)], sail);
    list.fill_convex(&[p(5.0, -48.0), p(14.0, -46.0), p(14.0, -6.0), p(5.0, -5.0)], sail_shade);
    list.fill_convex(&[p(-24.0, -29.0), p(-6.0, -9.0), p(-24.0, -6.0)], sail);
    // The pennant.
    let tip = p(18.0 + pose.flap * 3.0, -47.0 + pose.flap);
    list.fill_convex(&[p(2.0, -50.0), tip, p(2.0, -44.0)], lit(rgb(228, 72, 62)));
    // Hull.
    let hull = [
        p(-50.0, -2.0),
        p(46.0, -2.0),
        p(62.0, -7.0),
        p(48.0, 10.0),
        p(14.0, 18.0),
        p(-28.0, 15.0),
        p(-50.0, 6.0),
    ];
    list.fill_convex(&hull, wood);
    list.line(p(-48.0, 3.0), p(52.0, 3.0), trim, 2.0 * scale);
    list.fill_convex(&[p(-46.0, -14.0), p(-28.0, -14.0), p(-28.0, -2.0), p(-46.0, -2.0)], lit(rgb(156, 107, 66)));
    if night > 0.0 {
        for ring in [3.0, 2.0, 1.0] {
            list.fill_circle(p(-37.0, -8.0), (2.5 + 4.0 * ring) * scale, LAMP.fade(night * 0.14), 24);
        }
    }
    list.fill_circle(p(-37.0, -8.0), 2.5 * scale, LAMP, 10);
    // Port holes.
    for x in [-14.0, 2.0, 18.0] {
        list.fill_circle(p(x, 8.0), 2.2 * scale, rgb(60, 38, 22).mix(LAMP, night), 10);
    }
    // The propeller at the stern, seen edge-on as it turns.
    let blade = 12.0 * pose.spin.cos();
    list.line(p(-54.0, 4.0 - blade), p(-54.0, 4.0 + blade), rgb(120, 128, 140), 3.0 * scale);
    list.fill_circle(p(-54.0, 4.0), 2.5 * scale, rgb(90, 96, 108), 10);
}

/// A Moon Stone: a faceted gem.
fn moon_stone(list: DrawList, u: Scale, c: Point, r: f32, colour: Colour) {
    let right = at(c.x + r * 0.78, c.y - r * 0.1);
    let gem = [at(c.x, c.y - r), right, at(c.x, c.y + r), at(c.x - r * 0.78, c.y - r * 0.1)];
    list.fill_convex(&gem, colour);
    list.fill_convex(&[gem[0], right, at(c.x, c.y + r * 0.05)], rgba(255, 255, 255, 0.35));
    list.closed_line(&gem, rgba(255, 255, 255, 0.55), u.px(1.2));
}

/// What's new's mark: a compass star, four long points and four short.
fn compass_star(list: DrawList, u: Scale, c: Point, r: f32, colour: Colour) {
    let points: [Point; 16] = std::array::from_fn(|k| {
        let angle = -PI * 0.5 + k as f32 * PI / 8.0;
        let radius = match k % 4 {
            0 => r * 1.08,
            2 => r * 0.55,
            _ => r * 0.30,
        };
        at(c.x + angle.cos() * radius, c.y + angle.sin() * radius)
    });
    list.fill_concave(&points, colour);
    list.fill_concave(&[points[0], points[1], c, points[15]], rgba(255, 255, 255, 0.35));
    list.closed_line(&points, rgba(255, 255, 255, 0.55), u.px(1.2));
    list.fill_circle(c, r * 0.16, rgba(255, 255, 255, 0.85), 12);
}

/// Controls' mark: a ship's wheel, a rim and eight spokes with their handles.
fn ship_wheel(list: DrawList, u: Scale, c: Point, r: f32, colour: Colour) {
    for k in 0..8 {
        let angle = k as f32 * PI / 4.0;
        let (x, y) = (angle.cos(), angle.sin());
        let out = |distance: f32| at(c.x + x * r * distance, c.y + y * r * distance);
        list.line(out(0.2), out(1.02), colour, r * 0.16);
        list.fill_circle(out(1.05), r * 0.14, colour, 10);
    }
    list.circle(c, r * 0.68, colour, 32, r * 0.2);
    list.circle(c, r * 0.68, rgba(255, 255, 255, 0.35), 32, u.px(1.0));
    list.fill_circle(c, r * 0.26, colour, 16);
    list.fill_circle(c, r * 0.11, rgba(255, 255, 255, 0.8), 12);
}

/// A deck's mark, with a glow that breathes while it is the current one (`glow` 0 for none).
pub fn deck_mark(list: DrawList, u: Scale, deck: Deck, c: Point, r: f32, glow: f32) {
    let colour = DECK_LOOKS[deck as usize].moon;
    if glow > 0.0 {
        for ring in [3.0, 2.0, 1.0] {
            list.fill_circle(c, r * (1.0 + 0.55 * ring), colour.fade(glow * 0.10), 32);
        }
    }
    match deck {
        Deck::Controls => ship_wheel(list, u, c, r, colour),
        Deck::Cutscenes | Deck::News => compass_star(list, u, c, r, colour),
        _ => moon_stone(list, u, c, r, colour),
    }
}

/// The sun, high on the right, in a soft haze.
fn sun(list: DrawList, u: Scale, c: Point, shown: f32) {
    for ring in (1..=14).rev() {
        list.fill_circle(c, u.px(30.0 + ring as f32 * 13.0), rgba(255, 246, 214, 0.035).fade(shown), 64);
    }
    list.fill_circle(c, u.px(34.0), rgba(255, 250, 230, 0.6).fade(shown), 48);
    list.fill_circle(c, u.px(28.0), rgb(255, 252, 238).fade(shown), 48);
}

/// A lamp in a window or on the ship.
const LAMP: Colour = rgb(255, 220, 140);

/// Arcadia's six moons, in the website's night colours: across and down the sky, how wide.
const MOONS: [(f32, f32, f32, Colour); 6] = [
    (0.09, 0.13, 21.0, rgb(255, 106, 82)),
    (0.21, 0.06, 10.0, rgb(95, 155, 255)),
    (0.29, 0.17, 7.0, rgb(201, 211, 226)),
    (0.71, 0.08, 14.0, rgb(255, 208, 74)),
    (0.79, 0.19, 9.0, rgb(95, 211, 138)),
    (0.89, 0.13, 27.0, rgb(180, 136, 255)),
];

/// A moon in its glow: bright towards the upper left, darker round the edge.
fn moon(list: DrawList, u: Scale, c: Point, r: f32, colour: Colour, shown: f32) {
    const STEPS: usize = 12;
    let r = u.px(r);
    for ring in 1..=10 {
        // Each ring lies over the last, so the glow is thickest at the moon and thins to nothing.
        let out = 1.0 - (ring - 1) as f32 / 10.0;
        list.fill_circle(c, r + (r * 0.8 + u.px(5.0)) * out * out, colour.fade(shown * 0.075), 48);
    }
    let (bright, dark) = (colour.mix(rgb(255, 255, 255), 0.65), colour.mix(rgb(0, 0, 0), 0.30));
    for step in 0..STEPS {
        // 1 at the edge, near 0 at the bright spot.
        let out = 1.0 - step as f32 / STEPS as f32;
        let shade = if out > 0.55 { colour.mix(dark, (out - 0.55) / 0.45) } else { bright.mix(colour, out / 0.55) };
        let place = at(c.x - r * 0.30 * (1.0 - out), c.y - r * 0.36 * (1.0 - out));
        list.fill_circle(place, r * out, shade.fade(shown), 48);
    }
}

/// The stars, thickest at the top of the sky, each twinkling in its own time.
fn stars(list: DrawList, u: Scale, size: Point, time: f64, shown: f32) {
    for i in 0..220 {
        let down = hash(i * 7 + 3);
        let place = at(size.x * hash(i * 5 + 11), size.y * 0.74 * down * (0.35 + 0.65 * down));
        let twinkle = 0.72 + 0.28 * wave(time * f64::from(0.6 + 1.6 * hash(i * 3 + 1)) + f64::from(i));
        let bright = 0.45 + 0.55 * hash(i * 17 + 5);
        let r = u.px(0.8 + 1.1 * hash(i * 13 + 2) * bright);
        list.fill_circle(place, r, rgb(238, 243, 255).fade(shown * bright * twinkle), 8);
    }
}

/// The sky button's mark: the crescent moon that brings the night, or the sun that brings the day
/// back.
pub fn sky_mark(list: DrawList, u: Scale, c: Point, r: f32, night: bool, colour: Colour) {
    if night {
        list.fill_circle(c, r * 0.52, colour, 24);
        for k in 0..8 {
            let angle = k as f32 * PI / 4.0;
            let out = |distance: f32| at(c.x + angle.cos() * r * distance, c.y + angle.sin() * r * distance);
            list.line(out(0.74), out(1.05), colour, u.px(2.0));
        }
        return;
    }
    // A disc with another, up and to the right of it, cut out: round the outside from one corner to
    // the other, and back along the cut.
    const ARC: usize = 16;
    let (cut, apart) = (r * 0.82, r * 0.52);
    let corner = (apart * apart + r * r - cut * cut) / (2.0 * apart);
    let (outer, inner) = ((corner / r).acos(), ((corner - apart) / cut).acos());
    let towards = -PI * 0.25;
    let points: [Point; ARC * 2] = std::array::from_fn(|i| {
        if i < ARC {
            let along = i as f32 / (ARC - 1) as f32;
            let angle = towards + outer + along * (2.0 * PI - 2.0 * outer);
            return at(c.x + angle.cos() * r, c.y + angle.sin() * r);
        }
        let along = (i - ARC + 1) as f32 / (ARC + 1) as f32;
        let angle = towards - inner - along * (2.0 * PI - 2.0 * inner);
        let centre = at(c.x + towards.cos() * apart, c.y + towards.sin() * apart);
        at(centre.x + angle.cos() * cut, centre.y + angle.sin() * cut)
    });
    list.fill_concave(&points, colour);
}

/// One row of the cloud sea at the horizon.
struct SeaRow {
    /// Below the horizon.
    drop: f32,
    speed: f32,
    /// Between puffs.
    step: f32,
    radius: f32,
    colour: Colour,
    at_night: Colour,
}

/// A hazy back row, then a white front row rolling by.
const SEA_ROWS: [SeaRow; 2] = [
    SeaRow { drop: -4.0, speed: 5.0, step: 64.0, radius: 44.0, colour: rgb(214, 226, 248), at_night: rgb(30, 50, 98) },
    SeaRow { drop: 30.0, speed: 9.0, step: 84.0, radius: 58.0, colour: rgb(250, 252, 255), at_night: NIGHT_SEA },
];

/// The front of the cloud sea by moonlight.
const NIGHT_SEA: Colour = rgb(44, 68, 118);

fn cloud_sea(list: DrawList, u: Scale, width: f32, horizon: f32, time: f64, hurry: f32, night: f32) {
    for (row, sea) in SEA_ROWS.iter().enumerate() {
        let base = horizon + u.px(sea.drop);
        let speed = u.px(sea.speed) * (1.0 + hurry * 10.0);
        let step = u.px(sea.step);
        let travelled = (time * f64::from(speed)) as f32;
        let first = (travelled / step).floor() as i32;
        let shift = travelled - first as f32 * step;
        for i in (-1..).take_while(|i| (*i as f32) * step < width + step * 2.0) {
            // Each puff keeps its size as it rolls along.
            let id = i + first;
            let row = row as i32;
            let r = u.px(sea.radius + 18.0 * hash(id * 13 + row * 101));
            let x = i as f32 * step - shift;
            let y = base + u.px(10.0 * hash(id * 7 + row) + wave(time * 0.6 + f64::from(id)) * 2.0);
            list.fill_circle(at(x, y), r, sea.colour.mix(sea.at_night, night), 48);
        }
    }
}

/// The far islands: across and down the sky, how wide, and the seed of their shape.
const FAR_ISLANDS: [(f32, f32, f32, i32); 4] =
    [(0.10, 0.60, 120.0, 3), (0.27, 0.66, 64.0, 9), (0.70, 0.63, 90.0, 5), (0.92, 0.57, 150.0, 11)];

/// The sky at `time`. `hurry` (0 to 1) rushes the clouds past as the ship leaves; `night` is 0 by
/// day, 1 by night, and between them while one turns into the other.
pub fn draw_sky(list: DrawList, u: Scale, size: Point, time: f64, hurry: f32, night: f32) {
    let Point { x: w, y: h } = size;
    let horizon = h * 0.80;
    let by = |day: Colour, at_night: Colour| day.mix(at_night, night);
    let (top, middle) = (by(rgb(38, 104, 206), rgb(4, 10, 28)), by(rgb(118, 178, 238), rgb(15, 36, 82)));
    let (low, warm) = (by(rgb(214, 234, 252), rgb(29, 58, 114)), by(rgb(252, 236, 210), rgb(58, 78, 138)));
    list.fill_rect_fade(at(0.0, 0.0), at(w, h * 0.45), top, middle);
    list.fill_rect_fade(at(0.0, h * 0.45), at(w, h * 0.70), middle, low);
    list.fill_rect_fade(at(0.0, h * 0.70), at(w, horizon), low, warm);
    list.fill_rect(at(0.0, horizon), at(w, h), by(rgb(220, 230, 248), rgb(34, 54, 104)), 0.0);

    if night > 0.0 {
        stars(list, u, size, time, night);
    }
    if night < 1.0 {
        sun(list, u, at(w * 0.84, h * 0.17), 1.0 - night);
    }
    if night > 0.0 {
        for (x, y, r, colour) in MOONS {
            moon(list, u, at(w * x, h * y), r, colour, night);
        }
    }

    // The islands, hazy, bobbing a little.
    for (x, y, width, seed) in FAR_ISLANDS {
        let bob = wave(time * 0.35 + f64::from(seed)) * u.px(4.0);
        let place = at(w * x, h * y + bob);
        island(list, place, u.px(width), seed, night);
    }

    // Clouds drifting by, the near ones faster.
    for i in 0..9 {
        let depth = 0.45 + 0.55 * hash(i * 5 + 1);
        let speed = u.px(6.0 + 16.0 * depth) * (1.0 + hurry * 14.0);
        let span = w + u.px(360.0);
        let x = (f64::from(hash(i * 3 + 2) * span) + time * f64::from(speed)) as f32 % span - u.px(180.0);
        let y = h * (0.08 + 0.55 * hash(i * 11 + 4));
        cloud(list, at(x, y), u.px(0.55 + 0.75 * depth), 0.55 + 0.4 * depth, i + 1, night);
    }

    // A few gulls, flapping their way across. They sleep at night.
    for i in if night < 1.0 { 0..4 } else { 0..0 } {
        let number = f64::from(i);
        let span = w + u.px(200.0);
        let speed = f64::from(u.px(28.0 + 8.0 * i as f32));
        let rush = f64::from(1.0 + hurry * 6.0);
        let x = (f64::from(hash(i * 19 + 7) * span) + time * speed * rush) as f32 % span - u.px(100.0);
        let y = h * (0.06 + 0.18 * hash(i * 23 + 5)) + wave(time * 0.7 + number * 2.0) * u.px(8.0);
        let flap = wave(time * (7.0 + number)) * 4.0;
        let k = u.px(1.3 + 0.4 * hash(i * 29 + 3));
        let wings = [
            at(x - 9.0 * k, y - flap * k),
            at(x - 3.0 * k, y - 1.0 * k),
            at(x, y + 1.5 * k),
            at(x + 3.0 * k, y - 1.0 * k),
            at(x + 9.0 * k, y - flap * k),
        ];
        list.open_line(&wings, rgba(52, 78, 128, 0.75).fade(1.0 - night), 1.8 * k);
    }

    cloud_sea(list, u, w, horizon, time, hurry, night);
    list.fill_rect(at(0.0, horizon + u.px(34.0)), at(w, h), by(rgb(250, 252, 255), NIGHT_SEA), 0.0);
}

/// The ship in its place: it crosses the sky in about a minute, and on Set Sail it leaves
/// (`sailing`, seconds since).
pub fn draw_ship(list: DrawList, u: Scale, size: Point, time: f64, sailing: Option<f64>, night: f32) {
    let Point { x: w, y: h } = size;
    let span = w + u.px(300.0);
    let mut x = (time * f64::from(u.px(22.0)) + f64::from(w) * 0.18) as f32 % span - u.px(150.0);
    let mut y = h * 0.15 + wave(time * 0.9) * u.px(6.0);
    let mut tilt = wave(time * 0.9 + 1.2) * 0.03;
    let mut scale = 1.2;
    if let Some(sailing) = sailing {
        let k = sailing as f32;
        x += k * k * u.px(900.0);
        y -= k * k * u.px(160.0);
        tilt -= (k * 0.25).min(0.18);
        scale += k * 0.6;
    }
    let scale = u.px(scale);
    // A contrail behind the stern.
    for i in 1..=10 {
        let puff = i as f32;
        let back = puff * 13.0 * scale;
        let thin = 0.5 * (1.0 - puff / 11.0);
        let wobble = wave(time * 2.0 + f64::from(i)) * 1.5;
        list.fill_circle(
            at(x - 58.0 * scale - back, y + 4.0 + wobble + puff * 0.6),
            (3.0 + puff * 0.9) * scale,
            rgba(255, 255, 255, thin).mix(rgba(120, 146, 200, thin), night),
            20,
        );
    }
    ship(list, &Pose { at: at(x, y), scale, tilt, spin: (time * 18.0) as f32, flap: wave(time * 7.0), night });
}
