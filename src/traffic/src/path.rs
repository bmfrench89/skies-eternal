//! A lane's path: a smooth curve through its waypoints, walked by distance.

pub type Vec3 = [f32; 3];

/// Distance between the curve's stored points, in world units (a ship is 6 to 12 across).
const SPACING: f32 = 15.0;
/// Headings are read this far ahead and behind, which rounds what corners the points leave.
const LOOK: f32 = 20.0;

pub struct Path {
    points: Vec<Vec3>,
    /// Distance along the curve to each point.
    at: Vec<f32>,
    closed: bool,
}

fn sub(a: Vec3, b: Vec3) -> Vec3 {
    [a[0] - b[0], a[1] - b[1], a[2] - b[2]]
}

fn length(v: Vec3) -> f32 {
    (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]).sqrt()
}

fn mix(a: Vec3, b: Vec3, t: f32) -> Vec3 {
    std::array::from_fn(|i| a[i] + (b[i] - a[i]) * t)
}

/// The centripetal Catmull-Rom curve from `p1` to `p2`: it has no loops or cusps, however
/// unevenly the waypoints lie.
fn curve(p0: Vec3, p1: Vec3, p2: Vec3, p3: Vec3, t: f32) -> Vec3 {
    let knot = |a, b| length(sub(a, b)).sqrt().max(1e-3);
    let t1 = knot(p0, p1);
    let t2 = t1 + knot(p1, p2);
    let t3 = t2 + knot(p2, p3);
    let t = t1 + (t2 - t1) * t;
    let a1 = mix(p0, p1, t / t1);
    let a2 = mix(p1, p2, (t - t1) / (t2 - t1));
    let a3 = mix(p2, p3, (t - t2) / (t3 - t2));
    let b1 = mix(a1, a2, t / t2);
    let b2 = mix(a2, a3, (t - t1) / (t3 - t1));
    mix(b1, b2, (t - t1) / (t2 - t1))
}

impl Path {
    /// Through `waypoints` (two or more, no two in a row alike); `closed` joins the last to the first.
    pub fn new(waypoints: &[Vec3], closed: bool) -> Path {
        let n = waypoints.len();
        let legs = if closed { n } else { n - 1 };
        let mut points = vec![waypoints[0]];
        for leg in 0..legs {
            let (p1, p2) = (waypoints[leg], waypoints[(leg + 1) % n]);
            // An open path's ends carry straight on.
            let p0 = match leg {
                0 if !closed => mix(p2, p1, 2.0),
                _ => waypoints[(leg + n - 1) % n],
            };
            let p3 = if !closed && leg + 2 == n { mix(p1, p2, 2.0) } else { waypoints[(leg + 2) % n] };
            let steps = (length(sub(p2, p1)) / SPACING).ceil().max(1.0) as usize;
            points.extend((1..=steps).map(|i| curve(p0, p1, p2, p3, i as f32 / steps as f32)));
        }
        let mut at = Vec::with_capacity(points.len());
        let mut total = 0.0;
        at.push(0.0);
        for pair in points.windows(2) {
            total += length(sub(pair[1], pair[0]));
            at.push(total);
        }
        Path { points, at, closed }
    }

    pub fn length(&self) -> f32 {
        self.at[self.at.len() - 1]
    }

    pub fn point(&self, distance: f32) -> Vec3 {
        let total = self.length();
        let d = if self.closed { distance.rem_euclid(total) } else { distance.clamp(0.0, total) };
        let next = self.at.partition_point(|&a| a <= d).clamp(1, self.at.len() - 1);
        let (from, to) = (self.at[next - 1], self.at[next]);
        mix(self.points[next - 1], self.points[next], (d - from) / (to - from).max(1e-6))
    }

    /// The way the path goes at `distance`, of length 1.
    pub fn direction(&self, distance: f32) -> Vec3 {
        let (mut from, mut to) = (distance - LOOK, distance + LOOK);
        if !self.closed {
            let total = self.length();
            // Keep both ends on the path, and apart.
            from = from.clamp(0.0, (total - LOOK).max(0.0));
            to = to.clamp(total.min(LOOK), total);
        }
        let v = sub(self.point(to), self.point(from));
        let l = length(v).max(1e-6);
        v.map(|c| c / l)
    }
}
