//! Which item of the tick before each item of a tick is.
//!
//! Items pair by identity: the same kind of draw, of the same model, from the same place in
//! the code, in the same task. One identity can draw many items in a tick (a row of trees, a
//! trail of footprints), and then the items' places in the world decide: they are drawn in
//! much the same order every tick, so the pairing is the alignment of the two lists that moves
//! the items least (four points of each, so that beams that share a mast are told apart by where
//! they point), where leaving one out on each side (one expired, one new) costs as much as
//! a move of about their spacing. An identity that is in only one of the two ticks pairs with the
//! same model in the same task drawn by another function (a person whose motions blend from one to
//! the next for a few ticks), and then without its model (a thing that shows another model each
//! tick is still that thing).
//!
//! Then things of one look that step into each other's places (`settle_by_place`): a ring of
//! sparkles, each drawn by a task of its own, looks still because each stands where the one before
//! it stood. Paired each with itself they would stand in their own gaps half way.

use crate::{Identity, ItemDesc};
use std::collections::{HashMap, HashSet};
use std::hash::Hash;

/// No item.
pub const NONE: u32 = u32::MAX;

/// What pairing reads of an item.
#[derive(Clone, Copy, Debug)]
pub struct Thing {
    kind: u32,
    id: Identity,
    /// In the world, or on the screen for an item drawn under no view.
    at: Option<[[f32; 3]; 4]>,
    /// How far it is from its view's eye (0 without one).
    distance: f32,
}

impl Thing {
    pub fn new(desc: &ItemDesc, views: &[[f32; 12]]) -> Self {
        let mut at = (desc.placed != 0 && desc.at.iter().flatten().all(|v| v.is_finite())).then_some(desc.at);
        let mut distance = 0.0;
        if let (Some(p), Some(view)) = (at, views.get(desc.view as usize)) {
            distance = length(p[0]);
            at = to_world(view, p);
        }
        Thing { kind: desc.kind, id: desc.id, at, distance }
    }
}

fn length(v: [f32; 3]) -> f32 {
    (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]).sqrt()
}

/// The points that the view (world to view, 3x4 row major) puts at `points`; none when the
/// view has no inverse.
fn to_world(v: &[f32; 12], points: [[f32; 3]; 4]) -> Option<[[f32; 3]; 4]> {
    let row = |r: usize| [v[r * 4], v[r * 4 + 1], v[r * 4 + 2]];
    let cross = |a: [f32; 3], b: [f32; 3]| {
        [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
    };
    let (a, b, c) = (row(0), row(1), row(2));
    let (bc, ca, ab) = (cross(b, c), cross(c, a), cross(a, b));
    let det = a[0] * bc[0] + a[1] * bc[1] + a[2] * bc[2];
    let world = points.map(|p| {
        let d = [p[0] - v[3], p[1] - v[7], p[2] - v[11]];
        std::array::from_fn(|i| (bc[i] * d[0] + ca[i] * d[1] + ab[i] * d[2]) / det)
    });
    world.iter().flatten().all(|w: &f32| w.is_finite()).then_some(world)
}

/// How far apart two items are, on average over their points; nothing when either's place is
/// not known.
fn apart(a: &Thing, b: &Thing) -> Option<f32> {
    let (a, b) = (a.at?, b.at?);
    Some(a.iter().zip(&b).map(|(a, b)| length([a[0] - b[0], a[1] - b[1], a[2] - b[2]])).sum::<f32>() / 4.0)
}

/// For each item of `cur`, the item of `prev` it is, or [`NONE`]. No item of `prev` is given
/// twice.
pub fn pair(cur: &[Thing], prev: &[Thing]) -> Vec<u32> {
    let mut out = vec![NONE; cur.len()];
    let mut used = vec![false; prev.len()];
    if prev.is_empty() {
        return out;
    }
    let whole = |t: &Thing| (t.kind, t.id);
    pair_by(cur, prev, whole, &mut out, &mut used);

    // By less than the whole, but only what the other tick has no such identity of: the newest of
    // a trail and the one that expired are of one identity, and are not one thing.
    let (now, before): (HashSet<_>, HashSet<_>) = (cur.iter().map(whole).collect(), prev.iter().map(whole).collect());
    for (slot, t) in used.iter_mut().zip(prev) {
        *slot |= now.contains(&whole(t));
    }
    const HELD: u32 = NONE - 1;
    for (slot, t) in out.iter_mut().zip(cur) {
        if *slot == NONE && before.contains(&whole(t)) {
            *slot = HELD;
        }
    }
    // Drawn by another function: a named model in the same task.
    let drawn_otherwise = |t: &Thing| if t.id.model != 0 { (0, Identity { site: 0, ..t.id }) } else { whole(t) };
    pair_by(cur, prev, drawn_otherwise, &mut out, &mut used);
    // Another model.
    pair_by(cur, prev, |t| (t.kind, Identity { model: 0, ..t.id }), &mut out, &mut used);
    for slot in out.iter_mut().filter(|slot| **slot == HELD) {
        *slot = NONE;
    }
    settle_by_place(cur, prev, &mut out);
    out
}

/// A move of less than this part of the distance from the eye is no reason to look for another partner,
/// and other partners must save more than it.
const SAVED: f32 = 0.1;
/// ... and go less than one part in this of the way. Over three battle sessions the rows that step into each
/// other's places kept at most 0.063 of it; sparks that fall past one another, and once two characters'
/// shadows, 0.086 and up.
const RATIO: f32 = 15.0;
/// The most offers (now times before) looked at for things of one look.
const OFFERS_MAX: usize = 1 << 16;

/// Pairs by nearness the things that one function draws with one model, whatever their task, where
/// that is plainly what the eye does. Each knot of things that would trade partners is judged whole: it
/// takes the nearer ones when they leave out at most one in four, go less than a fifteenth as far, and save
/// more than a tenth of its distance from the eye. Those left out are new: the end of a row that steps on by one
/// has nobody's place to stand in.
fn settle_by_place(cur: &[Thing], prev: &[Thing], out: &mut [u32]) {
    type Look = (u32, u64, u64, u64);
    let look = |t: &Thing| -> Look { (t.kind, t.id.callback, t.id.site, t.id.model) };
    let gone = |i: usize, j: u32| if j == NONE { None } else { apart(&cur[i], &prev[j as usize]) };
    let mut far: HashMap<Look, (Vec<u32>, Vec<u32>)> = HashMap::new();
    for (i, t) in cur.iter().enumerate() {
        if t.distance > 0.0 && gone(i, out[i]).is_some_and(|d| d > SAVED * t.distance) {
            far.entry(look(t)).or_default();
        }
    }
    if far.is_empty() {
        return;
    }
    for (i, t) in cur.iter().enumerate().filter(|(_, t)| t.at.is_some() && t.distance > 0.0) {
        if let Some(group) = far.get_mut(&look(t)) {
            group.0.push(i as u32);
        }
    }
    for (j, t) in prev.iter().enumerate().filter(|(_, t)| t.at.is_some() && t.distance > 0.0) {
        if let Some(group) = far.get_mut(&look(t)) {
            group.1.push(j as u32);
        }
    }
    for (now, before) in far.values() {
        if now.len() < 2 || before.len() < 2 || now.len().saturating_mul(before.len()) > OFFERS_MAX {
            continue;
        }
        let of_look: HashSet<u32> = before.iter().copied().collect();
        let mut offers: Vec<(f32, u32, u32)> = now
            .iter()
            .flat_map(|&i| before.iter().map(move |&j| (i, j)))
            .filter_map(|(i, j)| gone(i as usize, j).map(|d| (d, i, j)))
            .filter(|&(d, i, _)| d <= SAVED * cur[i as usize].distance)
            .collect();
        offers.sort_by(|x, y| x.0.total_cmp(&y.0).then(x.1.cmp(&y.1)).then(x.2.cmp(&y.2)));
        let (mut nearest, mut holder) = (HashMap::new(), HashMap::new()); // by now's, by before's
        for (d, i, j) in offers {
            if !nearest.contains_key(&i) && !holder.contains_key(&j) {
                nearest.insert(i, (j, d));
                holder.insert(j, i);
            }
        }
        let held: HashMap<u32, u32> =
            now.iter().map(|&i| (out[i as usize], i)).filter(|(j, _)| *j != NONE).collect();
        // One paired outside the look (it shows another model since) stays out of it.
        let mut seen: HashSet<u32> =
            now.iter().copied().filter(|&i| out[i as usize] != NONE && !of_look.contains(&out[i as usize])).collect();
        for &first in now {
            if !seen.insert(first) {
                continue;
            }
            let mut knot = vec![first];
            let mut at = 0;
            let mut whole = true;
            while at < knot.len() {
                let i = knot[at];
                at += 1;
                let others = [holder.get(&out[i as usize]), nearest.get(&i).and_then(|(j, _)| held.get(j))];
                for &other in others.into_iter().flatten() {
                    if seen.insert(other) {
                        knot.push(other);
                    }
                }
                // Its nearest may be a thing of before that is paired with one of another look.
                whole &= nearest.get(&i).is_none_or(|(j, _)| {
                    held.contains_key(j) || !out.contains(j)
                });
            }
            let (mut pairs, mut kept, mut away) = (0, 0, 0.0);
            let (mut as_found, mut as_near) = (0.0, 0.0);
            for &i in &knot {
                let was = gone(i as usize, out[i as usize]);
                pairs += usize::from(was.is_some());
                if let Some(&(_, d)) = nearest.get(&i) {
                    kept += 1;
                    away += cur[i as usize].distance;
                    as_near += d;
                    as_found += was.unwrap_or(d);
                }
            }
            if !whole || kept * 4 < pairs * 3 || as_found <= RATIO * as_near || as_found - as_near <= SAVED * away {
                continue;
            }
            for &i in &knot {
                out[i as usize] = nearest.get(&i).map_or(NONE, |&(j, _)| j);
            }
        }
    }
}

/// Pairs the items that have none yet with those not used yet of the same key.
fn pair_by<K: Hash + Eq>(
    cur: &[Thing],
    prev: &[Thing],
    key: impl Fn(&Thing) -> K,
    out: &mut [u32],
    used: &mut [bool],
) {
    let mut groups: HashMap<K, (Vec<u32>, Vec<u32>)> = HashMap::new();
    for (j, t) in prev.iter().enumerate().filter(|(j, _)| !used[*j]) {
        groups.entry(key(t)).or_default().1.push(j as u32);
    }
    for (i, t) in cur.iter().enumerate().filter(|(i, _)| out[*i] == NONE) {
        if let Some(group) = groups.get_mut(&key(t)) {
            group.0.push(i as u32);
        }
    }
    for (now, before) in groups.values() {
        if now.is_empty() {
            continue;
        }
        align(cur, prev, now, before, &mut |i, j| {
            out[i as usize] = j;
            used[j as usize] = true;
        });
    }
}

/// The most cells of an alignment's table. Longer lists pair in order, if they are as long
/// as each other.
const TABLE_MAX: usize = 1 << 22;

/// Pairs the items of one identity: `now` (into `cur`) with `before` (into `prev`), each in
/// the order drawn.
fn align(cur: &[Thing], prev: &[Thing], now: &[u32], before: &[u32], take: &mut impl FnMut(u32, u32)) {
    let (n, m) = (now.len(), before.len());
    let in_order = |take: &mut dyn FnMut(u32, u32)| now.iter().zip(before).for_each(|(&i, &j)| take(i, j));
    let known = |list: &[u32], of: &[Thing]| list.iter().all(|&k| of[k as usize].at.is_some());
    if (n == 1 && m == 1) || !known(now, cur) || !known(before, prev) || n.saturating_mul(m) > TABLE_MAX {
        if n == m {
            in_order(take);
        }
        return;
    }
    let cost = |a: usize, b: usize| apart(&cur[now[a] as usize], &prev[before[b] as usize]).unwrap_or(f32::MAX);

    // Leaving an item out costs their usual spacing, and at least a twentieth of how far away
    // they are (things drawn at one place, one over the other, have no spacing).
    let gap = {
        let mut spacing: Vec<f32> =
            before.windows(2).filter_map(|w| apart(&prev[w[0] as usize], &prev[w[1] as usize])).collect();
        spacing.sort_by(f32::total_cmp);
        let far = before.iter().map(|&j| prev[j as usize].distance).sum::<f32>() / m as f32;
        spacing.get(spacing.len() / 2).copied().unwrap_or(0.0).max(far * 0.05).max(1e-3)
    };

    // best[a][b]: the least cost of now[a..] with before[b..].
    let width = m + 1;
    let mut best = vec![0f32; (n + 1) * width];
    for a in (0..=n).rev() {
        for b in (0..=m).rev() {
            best[a * width + b] = match (a < n, b < m) {
                (false, false) => 0.0,
                (true, false) => best[(a + 1) * width + b] + gap,
                (false, true) => best[a * width + b + 1] + gap,
                (true, true) => (best[(a + 1) * width + b + 1] + cost(a, b))
                    .min(best[(a + 1) * width + b] + gap)
                    .min(best[a * width + b + 1] + gap),
            };
        }
    }
    let mut found = Vec::with_capacity(n.min(m));
    let (mut left, mut unused) = (Vec::new(), Vec::new());
    let (mut a, mut b) = (0, 0);
    while a < n && b < m {
        let here = best[a * width + b];
        if here == best[(a + 1) * width + b + 1] + cost(a, b) {
            found.push((a, b));
            a += 1;
            b += 1;
        } else if here == best[(a + 1) * width + b] + gap {
            left.push(a);
            a += 1;
        } else {
            unused.push(b);
            b += 1;
        }
    }
    left.extend(a..n);
    unused.extend(b..m);

    // As many as before, and the alignment left some out: right when the rest hardly moved (a
    // trail that lost its oldest and gained a new one), but a set that all moved further than
    // the gap allows (a fast ship's parts) is the same set, in order.
    if n == m && !left.is_empty() {
        let mean = |sum: f32, count: usize| sum / count.max(1) as f32;
        let aligned = mean(found.iter().map(|&(a, b)| cost(a, b)).sum(), found.len());
        let ordered = mean((0..n).map(|k| cost(k, k)).sum(), n);
        if found.len() * 2 < n || aligned > ordered * 0.1 {
            in_order(take);
            return;
        }
    }
    for &(a, b) in &found {
        take(now[a], before[b]);
    }

    // What the order left out (a list sorted another way each tick): the nearest first, well
    // within their spacing, so that one that went and a new one are not taken for one thing.
    let mut near: Vec<(f32, usize, usize)> = left
        .iter()
        .flat_map(|&a| unused.iter().map(move |&b| (a, b)))
        .map(|(a, b)| (cost(a, b), a, b))
        .filter(|&(d, _, _)| d < 0.5 * gap)
        .collect();
    near.sort_by(|x, y| x.0.total_cmp(&y.0).then(x.1.cmp(&y.1)).then(x.2.cmp(&y.2)));
    let (mut taken_a, mut taken_b) = (vec![false; n], vec![false; m]);
    for (_, a, b) in near {
        if !taken_a[a] && !taken_b[b] {
            taken_a[a] = true;
            taken_b[b] = true;
            take(now[a], before[b]);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const LOOK: [f32; 12] = [1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0];

    fn thing(task: u64, model: u64, at: [f32; 3]) -> Thing {
        shaped(task, model, [at; 4])
    }

    fn shaped(task: u64, model: u64, at: [[f32; 3]; 4]) -> Thing {
        let id = Identity { task, callback: 1, site: 2, model };
        Thing::new(&ItemDesc { kind: 1, view: 0, id, owner: 0, at, placed: 1 }, &[LOOK])
    }

    fn row(xs: &[f32]) -> Vec<Thing> {
        xs.iter().map(|&x| thing(1, 1, [x, 0.0, 100.0])).collect()
    }

    #[test]
    fn a_thing_alone_pairs_however_far_it_moved() {
        assert_eq!(pair(&row(&[900.0]), &row(&[0.0])), [0]);
        // Another task's is another thing.
        assert_eq!(pair(&[thing(2, 1, [0.0; 3])], &[thing(1, 1, [0.0; 3])]), [NONE]);
    }

    #[test]
    fn a_trail_that_lost_its_oldest_stands_still() {
        assert_eq!(pair(&row(&[10.0, 20.0, 30.0, 40.0]), &row(&[0.0, 10.0, 20.0, 30.0])), [1, 2, 3, NONE]);
        // Drawn newest first.
        assert_eq!(pair(&row(&[40.0, 30.0, 20.0, 10.0]), &row(&[30.0, 20.0, 10.0, 0.0])), [NONE, 0, 1, 2]);
    }

    #[test]
    fn a_set_that_moved_as_one_keeps_its_order() {
        assert_eq!(pair(&row(&[3.0, 13.0, 23.0]), &row(&[0.0, 10.0, 20.0])), [0, 1, 2]);
        assert_eq!(pair(&row(&[500.0, 510.0, 520.0]), &row(&[0.0, 10.0, 20.0])), [0, 1, 2]);
        // Two layers at one place.
        assert_eq!(pair(&row(&[4.0, 4.0]), &row(&[0.0, 0.0])), [0, 1]);
    }

    #[test]
    fn one_gone_from_the_middle_shifts_nothing() {
        assert_eq!(pair(&row(&[1.0, 41.0, 61.0]), &row(&[0.0, 20.0, 40.0, 60.0])), [0, 2, 3]);
        assert_eq!(pair(&row(&[1.0, 21.0, 41.0, 61.0]), &row(&[0.0, 40.0, 60.0])), [0, NONE, 1, 2]);
    }

    #[test]
    fn a_list_drawn_in_another_order_pairs_by_place() {
        assert_eq!(pair(&row(&[80.0, 0.0, 40.0]), &row(&[0.0, 40.0, 80.0])), [2, 0, 1]);
    }

    #[test]
    fn beams_that_share_a_mast_pair_by_where_they_point() {
        let mast = [0.0, 0.0, 100.0];
        let beam = |degrees: f32| {
            let (sin, cos) = degrees.to_radians().sin_cos();
            shaped(1, 1, [mast, [20.0 * cos, 20.0 * sin, 100.0], mast, mast])
        };
        let beams = |list: &[f32]| list.iter().map(|&d| beam(d)).collect::<Vec<_>>();
        // The first goes, each turns by 5 degrees, and one appears at the end.
        assert_eq!(pair(&beams(&[95.0, 185.0, 275.0]), &beams(&[0.0, 90.0, 180.0])), [1, 2, NONE]);
        assert_eq!(pair(&beams(&[95.0, 185.0]), &beams(&[0.0, 90.0, 180.0])), [1, 2]);
    }

    #[test]
    fn a_ring_whose_sparkles_step_into_the_next_place_stands_still() {
        // Each of a task of its own, 40 apart on a line, 100 from the eye; the last steps into a new place.
        let ring = |from: usize| -> Vec<Thing> {
            (0..5).map(|k| thing(k as u64 + 1, 1, [40.0 * (k + from) as f32 - 80.0, 0.0, 100.0])).collect()
        };
        assert_eq!(pair(&ring(1), &ring(0)), [1, 2, 3, 4, NONE]);
        // A crowd that walks by less than a tenth of its distance keeps to itself.
        let crowd = |x: f32| -> Vec<Thing> {
            (0..5).map(|k| thing(k + 1, 1, [9.0 * k as f32 + x, 0.0, 100.0])).collect()
        };
        assert_eq!(pair(&crowd(9.0), &crowd(0.0)), [0, 1, 2, 3, 4]);
        // Nor do things that fall fast, though each comes nearer to where another was than to where it was.
        let fall = |y: f32| -> Vec<Thing> { (0..4).map(|k| thing(k + 1, 1, [0.0, 40.0 * k as f32 - y, 100.0])).collect() };
        assert_eq!(pair(&fall(32.0), &fall(0.0)), [0, 1, 2, 3]);
        // Two that fly far and come no nearer to each other's place do too, and so does another model.
        let two = |x: f32| vec![thing(1, 1, [x, 0.0, 100.0]), thing(2, 1, [x, 90.0, 100.0])];
        assert_eq!(pair(&two(60.0), &two(0.0)), [0, 1]);
        let odd = |a: f32, b: f32| vec![thing(1, 1, [a, 0.0, 100.0]), thing(2, 2, [b, 0.0, 100.0])];
        assert_eq!(pair(&odd(40.0, 80.0), &odd(0.0, 40.0)), [0, 1]);
    }

    #[test]
    fn the_camera_is_taken_out() {
        // The eye moved by 40 along x: things that stand still in the world.
        let mut moved = LOOK;
        moved[3] = -40.0;
        let now: Vec<Thing> = [0.0f32, 40.0, 80.0]
            .iter()
            .map(|x| {
                let id = Identity { task: 1, callback: 1, site: 2, model: 1 };
                Thing::new(&ItemDesc { kind: 1, view: 0, id, owner: 0, at: [[x - 40.0, 0.0, 100.0]; 4], placed: 1 }, &[moved])
            })
            .collect();
        assert_eq!(now[1].at, Some([[40.0, 0.0, 100.0]; 4]));
        assert_eq!(pair(&now, &row(&[0.0, 40.0, 80.0])), [0, 1, 2]);
    }

    #[test]
    fn a_turned_view_has_its_inverse() {
        // A quarter turn round y, then a move.
        let view = [0.0, 0.0, -1.0, 5.0, 0.0, 1.0, 0.0, 6.0, 1.0, 0.0, 0.0, 7.0];
        // The world's (1, 2, 3) is at (-3 + 5, 2 + 6, 1 + 7).
        assert_eq!(to_world(&view, [[2.0, 8.0, 8.0]; 4]), Some([[1.0, 2.0, 3.0]; 4]));
        assert_eq!(to_world(&[0.0; 12], [[1.0; 3]; 4]), None);
    }

    #[test]
    fn a_model_drawn_by_another_function_is_still_itself() {
        let id = Identity { task: 1, callback: 1, site: 2, model: 1 };
        let item = |kind, id| Thing::new(&ItemDesc { kind, id, ..Default::default() }, &[]);
        let walking = [item(1, id), item(1, Identity { task: 2, ..id })];
        // The first starts to blend into another motion; a strip has no model to go by.
        let blending = [item(6, Identity { site: 3, ..id }), item(1, Identity { task: 2, ..id })];
        assert_eq!(pair(&blending, &walking), [0, 1]);
        assert_eq!(pair(&walking, &blending), [0, 1]);
        let strip = |kind, site| [item(kind, Identity { model: 0, site, ..id })];
        assert_eq!(pair(&strip(3, 3), &strip(4, 2)), [NONE]);
    }

    #[test]
    fn a_thing_that_shows_another_model_is_still_itself() {
        let now = [thing(1, 7, [1.0, 0.0, 9.0]), thing(1, 5, [50.0, 0.0, 9.0])];
        let before = [thing(1, 5, [50.0, 0.0, 9.0]), thing(1, 6, [0.0, 0.0, 9.0])];
        assert_eq!(pair(&now, &before), [1, 0]);
    }

    #[test]
    fn without_places_only_equal_counts_pair() {
        let id = Identity { task: 1, callback: 1, site: 2, model: 1 };
        let one = Thing::new(&ItemDesc { kind: 1, id, ..Default::default() }, &[]);
        assert_eq!(pair(&[one; 2], &[one; 2]), [0, 1]);
        assert_eq!(pair(&[one; 2], &[one; 3]), [NONE, NONE]);
    }
}
