//! A touch screen (the Android handhelds'). aurora turns SDL's touch-to-mouse events off and hands
//! ImGui only its mouse and keyboard events, so the launcher takes the finger events itself and
//! each frame gives ImGui the first finger as a touch-screen mouse.
//!
//! A finger lifted near where it went down is a tap (a click where it lifted). One that travels
//! further drags what is under it, as a phone would: the list follows the finger one to one, keeps
//! gliding when the finger flicks off, and nothing is clicked. A finger that lands on a scrollbar,
//! or a thumb's width beside it, holds the scrollbar itself: the grab jumps under it and follows it
//! up and down. A touch on a gliding list stops it without clicking.

use super::system::{self, touch_mouse, Finger, Fingers, FINGER_DOWN, FINGER_MOVED, FINGER_UP};
use crate::imgui::{at, Point};
use crate::screen::Scale;

/// What the first finger does.
#[derive(Clone, Copy, Debug)]
enum Hold {
    /// Down, and not far from where it landed. `caught`: it stopped a gliding list, so it clicks
    /// nothing.
    Press { start: Point, caught: bool },
    /// Dragging a list, which was at `scroll` when the finger was at `from`.
    Drag { from: f32, scroll: f32 },
    /// The mouse with its button held: on a scrollbar's centre line `x`, however far beside it the
    /// finger is, or (none) where the finger is.
    Button { x: Option<f32> },
}

#[derive(Clone, Copy, Debug)]
struct Sample {
    time: u64,
    y: f32,
}

/// A list a flick left moving.
#[derive(Clone, Copy, Debug)]
struct Glide {
    /// Units a second; positive moves the content down.
    speed: f32,
    since: u64,
}

pub struct TouchFeed {
    fingers: Fingers,
    scale: Scale,
    /// ImGui's own way with scrollbars, given back at the end.
    scrollbar_pages: bool,
    held: Option<(u64, Hold)>,
    samples: Vec<Sample>,
    /// The window being dragged or gliding, and how far down it is.
    list: Option<(u32, f32)>,
    glide: Option<Glide>,
}

impl TouchFeed {
    pub fn start(scale: Scale) -> TouchFeed {
        let scrollbar_pages = touch_mouse::set_scrollbar_pages(true);
        touch_mouse::set_scrollbar_pages(scrollbar_pages);
        TouchFeed {
            fingers: Fingers::watch(),
            scale,
            scrollbar_pages,
            held: None,
            samples: Vec::new(),
            list: None,
            glide: None,
        }
    }

    /// Once a frame, before it begins. `direct`: the first finger is the mouse with its button held,
    /// as the touch controls' editor wants for dragging (no scrolling, no click on lifting).
    pub fn feed(&mut self, direct: bool) {
        let size = touch_mouse::display_size();
        for finger in self.fingers.take() {
            let place = at(finger.x * size.x, finger.y * size.y);
            match self.held {
                None if finger.phase == FINGER_DOWN => {
                    let hold = if direct { self.grab(place) } else { self.land(place, finger.time) };
                    self.held = Some((finger.id, hold));
                }
                // A second finger is ignored: only the first one points.
                Some((id, hold)) if finger.id == id && finger.phase != FINGER_DOWN => {
                    self.held = self.follow(hold, place, finger).map(|hold| (id, hold));
                }
                _ => {}
            }
        }
        self.keep_gliding();
    }

    /// The finger holds the mouse's button where it is.
    fn grab(&mut self, place: Point) -> Hold {
        self.glide = None;
        touch_mouse::point(place);
        touch_mouse::press(true);
        Hold::Button { x: None }
    }

    fn land(&mut self, place: Point, time: u64) -> Hold {
        let caught = self.glide.take().is_some();
        self.samples.clear();
        self.samples.push(Sample { time, y: place.y });
        // A finger on a scrollbar drags its grab, which jumps to where the finger is rather than
        // paging.
        touch_mouse::set_scrollbar_pages(false);
        // The bar itself, 18 units wide on a handheld, is too thin to hit reliably with a finger.
        let (inward, outward) = (self.scale.px(24.0), self.scale.px(8.0));
        if let Some(x) = touch_mouse::scrollbar_at(place, inward, outward) {
            touch_mouse::point(at(x, place.y));
            touch_mouse::press(true);
            return Hold::Button { x: Some(x) };
        }
        touch_mouse::point(place);
        Hold::Press { start: place, caught }
    }

    /// The held finger moved or left. How it is held now, or none once it has left.
    fn follow(&mut self, mut hold: Hold, place: Point, finger: Finger) -> Option<Hold> {
        let lifted = finger.phase != FINGER_MOVED;
        if let Hold::Button { x } = hold {
            touch_mouse::point(at(x.unwrap_or(place.x), place.y));
            if lifted {
                touch_mouse::press(false);
            }
            return (!lifted).then_some(hold);
        }
        self.samples.push(Sample { time: finger.time, y: place.y });
        let old = |sample: &Sample| finger.time.saturating_sub(sample.time) > 100_000_000;
        while self.samples.len() > 2 && old(&self.samples[0]) {
            self.samples.remove(0);
        }
        if let Hold::Press { start, .. } = hold {
            if (place.x - start.x).hypot(place.y - start.y) > self.scale.px(10.0) {
                self.list = touch_mouse::scrollable_at(start);
                hold = Hold::Drag { from: start.y, scroll: self.list.map_or(0.0, |(_, scroll)| scroll) };
            }
        }
        match hold {
            Hold::Drag { from, scroll } => {
                // One to one: the line under the finger stays under it.
                self.scroll_to(scroll - (place.y - from));
                if finger.phase == FINGER_UP {
                    let speed = self.flick_speed(finger.time);
                    self.glide = (speed != 0.0).then(|| Glide { speed, since: system::ticks() });
                }
            }
            Hold::Press { caught, .. } => {
                touch_mouse::point(place);
                if finger.phase == FINGER_UP && !caught {
                    touch_mouse::press(true);
                    touch_mouse::press(false);
                }
            }
            Hold::Button { .. } => {}
        }
        (!lifted).then_some(hold)
    }

    /// Scrolls the dragged list to `y`; false when it is past either end.
    fn scroll_to(&mut self, y: f32) -> bool {
        let Some((id, scroll)) = &mut self.list else {
            return false;
        };
        match touch_mouse::scroll(*id, y) {
            Some(reached) => {
                *scroll = reached;
                reached == y
            }
            None => false,
        }
    }

    /// The finger's speed over its last tenth of a second, in units a second (positive moves the
    /// content down). A finger that stopped before lifting has none.
    fn flick_speed(&self, lifted: u64) -> f32 {
        let [first, .., last] = self.samples[..] else {
            return 0.0;
        };
        if lifted.saturating_sub(last.time) > 60_000_000 {
            return 0.0;
        }
        let seconds = last.time.saturating_sub(first.time) as f64 / 1e9;
        if seconds > 0.005 {
            (f64::from(last.y - first.y) / seconds) as f32
        } else {
            0.0
        }
    }

    /// After a flick the list keeps moving and slows like a phone's (its speed falls by e every
    /// 0.325 s, so it travels about a third of a second's worth of the flick), until it is slow or at
    /// the top or the bottom.
    fn keep_gliding(&mut self) {
        let (Some(glide), Some((_, scroll))) = (self.glide.take(), self.list) else {
            return;
        };
        let now = system::ticks();
        let seconds = (now.saturating_sub(glide.since) as f64 / 1e9) as f32;
        if !self.scroll_to(scroll - glide.speed * seconds) {
            return;
        }
        let speed = glide.speed * (-seconds / 0.325).exp();
        if speed.abs() >= self.scale.px(20.0) {
            self.glide = Some(Glide { speed, since: now });
        }
    }
}

impl Drop for TouchFeed {
    fn drop(&mut self) {
        touch_mouse::set_scrollbar_pages(self.scrollbar_pages);
    }
}
