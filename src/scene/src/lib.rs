//! The retained scene of Skies Eternal 2.0 (the development notes, decision 0054).
//!
//! Each tick the engine's C draw functions record one item per call that game code made:
//! its identity (the task, the call site, the model), the view it was drawn under, and the
//! engine state the draw reads, as tagged byte sections. The scene keeps the open tick's
//! items in order and the tick before's, matches the two by identity when a tick closes,
//! and hands items back to C to be drawn.
//!
//! The scene does not interpret the state it stores: a section is bytes, and what they mean is
//! the C side's business. What it adds is order, the pairs (which item of the tick before each
//! item is, `pairs`), from the plain values of the description alone, and the counts: how many
//! items a tick has, how many bytes of each kind of state they carry, and how much of it
//! changes tick to tick. Nothing here is particular to one game.
//!
//! [`Scene`] is the plain Rust type (tested here); `ffi` puts one behind the C interface
//! of `include/skies_scene.h`.

mod ffi;
mod pairs;

pub use pairs::NONE;

/// Kinds of state section, as `SkiesSceneSectionKind` numbers them.
pub const SECTION_KINDS: usize = 8;
/// Engine draw function numbers are below this.
pub const KINDS: usize = 64;

/// What drew an item (`SkiesSceneIdentity`).
#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Hash)]
pub struct Identity {
    pub task: u64,
    pub callback: u64,
    pub site: u64,
    pub model: u64,
}

/// An item's description (`SkiesSceneItemDesc`).
#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct ItemDesc {
    pub kind: u32,
    pub view: u32,
    pub id: Identity,
    /// The C side's own word, given back with the item and never read here.
    pub owner: u64,
    /// Four points of the item, the same four each tick, in its view's space, when `placed`
    /// is not 0: where it is, which way it is turned and how large it is.
    pub at: [[f32; 3]; 4],
    pub placed: u32,
}

/// One stored section: its kind, size and where its bytes start in the tick's arena.
#[derive(Clone, Copy, Debug)]
struct Section {
    kind: u32,
    size: u32,
    /// Offset in 16-byte units.
    at: u32,
}

#[derive(Clone, Copy, Debug)]
struct Item {
    desc: ItemDesc,
    first: u32,
    count: u32,
}

/// One tick's items and their bytes.
#[derive(Default)]
struct Tick {
    number: u32,
    items: Vec<Item>,
    sections: Vec<Section>,
    /// Section bytes, each section starting on a 16-byte boundary.
    arena: Vec<u128>,
    views: Vec<[f32; 12]>,
    flushes: u32,
}

impl Tick {
    fn clear(&mut self, number: u32) {
        self.number = number;
        self.items.clear();
        self.sections.clear();
        self.arena.clear();
        self.views.clear();
        self.flushes = 0;
    }

    fn bytes(&self, section: &Section) -> &[u8] {
        let start = section.at as usize;
        let units = (section.size as usize).div_ceil(16);
        let words = &self.arena[start..start + units];
        // SAFETY: u128 has no padding and any byte pattern is valid; the slice covers
        // `units * 16 >= size` bytes of the arena.
        let all = unsafe { std::slice::from_raw_parts(words.as_ptr() as *const u8, units * 16) };
        &all[..section.size as usize]
    }

    fn item_sections(&self, item: &Item) -> &[Section] {
        &self.sections[item.first as usize..(item.first + item.count) as usize]
    }

    fn item_bytes(&self, item: &Item) -> u64 {
        std::mem::size_of::<ItemDesc>() as u64
            + self.item_sections(item).iter().map(|s| s.size as u64).sum::<u64>()
    }
}

/// The counts (`SkiesSceneStats`).
#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct Stats {
    pub ticks: u32,
    pub items: u32,
    pub views: u32,
    pub flushes: u32,
    pub bytes: u64,
    pub section_bytes: [u64; SECTION_KINDS],
    pub section_max: [u32; SECTION_KINDS],
    pub matched: u32,
    pub new_items: u32,
    pub gone: u32,
    pub section_changed: [u32; SECTION_KINDS],
    pub refused: u32,
    pub items_max: u32,
    pub bytes_max: u64,
    pub items_total: u64,
    pub bytes_total: u64,
    pub matched_total: u64,
    pub new_total: u64,
    pub gone_total: u64,
    pub kind_items: [u32; KINDS],
    pub kind_bytes: [u64; KINDS],
}

impl Default for Stats {
    fn default() -> Self {
        Stats {
            ticks: 0,
            items: 0,
            views: 0,
            flushes: 0,
            bytes: 0,
            section_bytes: [0; SECTION_KINDS],
            section_max: [0; SECTION_KINDS],
            matched: 0,
            new_items: 0,
            gone: 0,
            section_changed: [0; SECTION_KINDS],
            refused: 0,
            items_max: 0,
            bytes_max: 0,
            items_total: 0,
            bytes_total: 0,
            matched_total: 0,
            new_total: 0,
            gone_total: 0,
            kind_items: [0; KINDS],
            kind_bytes: [0; KINDS],
        }
    }
}

/// A section handed to [`Scene::record`]: its kind and bytes.
pub struct SectionIn<'a> {
    pub kind: u32,
    pub bytes: &'a [u8],
}

/// An item as [`Scene::pending_item`] gives it back.
pub struct ItemOut<'a> {
    pub index: u32,
    pub desc: &'a ItemDesc,
    sections: &'a [Section],
    tick: &'a Tick,
}

impl<'a> ItemOut<'a> {
    /// Its sections: their kinds and bytes.
    pub fn sections(&self) -> impl Iterator<Item = (u32, &'a [u8])> {
        let tick = self.tick;
        self.sections.iter().map(move |s| (s.kind, tick.bytes(s)))
    }
}

/// The scene: the open tick, the tick before, and the counts.
#[derive(Default)]
pub struct Scene {
    current: Tick,
    previous: Tick,
    open: bool,
    /// Whether `previous` holds a closed tick that the open one may pair with.
    have_previous: bool,
    drawn: u32,
    /// For each item of the last closed tick, the item it was in the tick before, or `NONE`.
    pairs: Vec<u32>,
    stats: Stats,
}

/// Why [`Scene::record`] refused an item.
#[derive(Debug, PartialEq, Eq)]
pub enum Refused {
    NoTick,
}

impl Scene {
    pub fn new() -> Self {
        Self::default()
    }

    /// Opens a tick. A closed tick becomes the tick before; an open one (never closed:
    /// the game skipped the close) is dropped, and the new tick pairs with nothing.
    pub fn tick_begin(&mut self, number: u32) {
        if self.open {
            self.have_previous = false;
        } else if !self.current.items.is_empty() || self.stats.ticks > 0 {
            std::mem::swap(&mut self.current, &mut self.previous);
            self.have_previous = true;
        }
        // Pairs are between one tick and the next: not across ticks that recorded nothing.
        self.have_previous &= self.previous.number.wrapping_add(1) == number;
        self.current.clear(number);
        self.pairs.clear();
        self.drawn = 0;
        self.open = true;
    }

    pub fn is_open(&self) -> bool {
        self.open
    }

    /// Closes the open tick. `pairs` finds which item of the tick before each of its items is, and
    /// `counts` counts it, which takes the pairs too; without either the tick only becomes the one before.
    pub fn tick_end(&mut self, pairs: bool, counts: bool) {
        if !self.open {
            return;
        }
        self.open = false;
        self.stats.ticks += 1;
        if pairs || counts {
            self.pair();
        }
        if counts {
            self.count();
        }
    }

    /// Which item of the tick before each one is.
    fn pair(&mut self) {
        let (cur, prev) = (&self.current, &self.previous);
        let old: &[Item] = if self.have_previous { &prev.items } else { &[] };
        self.pairs = pairs::pair(
            &cur.items.iter().map(|i| pairs::Thing::new(&i.desc, &cur.views)).collect::<Vec<_>>(),
            &old.iter().map(|i| pairs::Thing::new(&i.desc, &prev.views)).collect::<Vec<_>>(),
        );
    }

    fn count(&mut self) {
        let cur = &self.current;
        let s = &mut self.stats;
        s.items = cur.items.len() as u32;
        s.views = cur.views.len() as u32;
        s.flushes = cur.flushes;
        s.section_bytes = [0; SECTION_KINDS];
        s.section_changed = [0; SECTION_KINDS];
        s.kind_items = [0; KINDS];
        s.kind_bytes = [0; KINDS];
        let mut bytes = 0u64;
        for item in &cur.items {
            let ib = cur.item_bytes(item);
            bytes += ib;
            let k = (item.desc.kind as usize).min(KINDS - 1);
            s.kind_items[k] += 1;
            s.kind_bytes[k] += ib;
            for sec in cur.item_sections(item) {
                let sk = (sec.kind as usize).min(SECTION_KINDS - 1);
                s.section_bytes[sk] += sec.size as u64;
                s.section_max[sk] = s.section_max[sk].max(sec.size);
            }
        }
        s.bytes = bytes;
        s.items_max = s.items_max.max(s.items);
        s.bytes_max = s.bytes_max.max(bytes);
        s.items_total += s.items as u64;
        s.bytes_total += bytes;

        let prev = &self.previous;
        let old: &[Item] = if self.have_previous { &prev.items } else { &[] };
        let mut matched = 0u32;
        for (item, &p) in cur.items.iter().zip(&self.pairs) {
            if p == NONE {
                continue;
            }
            matched += 1;
            let was = prev.item_sections(&prev.items[p as usize]);
            let mut changed = [false; SECTION_KINDS];
            for sec in cur.item_sections(item) {
                let sk = (sec.kind as usize).min(SECTION_KINDS - 1);
                let other = was.iter().find(|o| o.kind == sec.kind);
                changed[sk] |= !other.is_some_and(|o| prev.bytes(o) == cur.bytes(sec));
            }
            for (count, changed) in s.section_changed.iter_mut().zip(changed) {
                *count += changed as u32;
            }
        }
        let fresh = cur.items.len() as u32 - matched;
        s.gone = old.len() as u32 - matched;
        s.matched = matched;
        s.new_items = fresh;
        s.matched_total += matched as u64;
        s.new_total += fresh as u64;
        s.gone_total += s.gone as u64;
    }

    /// Notes a view; the same as the last one is not added again.
    pub fn view(&mut self, view: &[f32; 12]) -> u32 {
        if let Some(last) = self.current.views.last() {
            if last == view {
                return (self.current.views.len() - 1) as u32;
            }
        }
        self.current.views.push(*view);
        (self.current.views.len() - 1) as u32
    }

    pub fn views(&self) -> &[[f32; 12]] {
        &self.current.views
    }

    /// Records an item and returns its index.
    pub fn record<'a>(
        &mut self,
        desc: &ItemDesc,
        sections: impl IntoIterator<Item = SectionIn<'a>>,
    ) -> Result<u32, Refused> {
        if !self.open {
            self.stats.refused += 1;
            return Err(Refused::NoTick);
        }
        let cur = &mut self.current;
        let index = cur.items.len() as u32;
        let first = cur.sections.len() as u32;
        for sec in sections {
            let at = cur.arena.len() as u32;
            let (whole, rest) = sec.bytes.split_at(sec.bytes.len() & !15);
            cur.arena.reserve(sec.bytes.len().div_ceil(16));
            // SAFETY: there is room for the whole units after the arena's end, and the copy fills them.
            unsafe {
                let end = cur.arena.as_mut_ptr().add(cur.arena.len()) as *mut u8;
                std::ptr::copy_nonoverlapping(whole.as_ptr(), end, whole.len());
                cur.arena.set_len(cur.arena.len() + whole.len() / 16);
            }
            if !rest.is_empty() {
                let mut last = [0u8; 16];
                last[..rest.len()].copy_from_slice(rest);
                cur.arena.push(u128::from_ne_bytes(last));
            }
            cur.sections.push(Section { kind: sec.kind, size: sec.bytes.len() as u32, at });
        }
        cur.items.push(Item { desc: *desc, first, count: cur.sections.len() as u32 - first });
        Ok(index)
    }

    pub fn note_refused(&mut self) {
        self.stats.refused += 1;
    }

    /// Items recorded and not yet handed out.
    pub fn pending(&self) -> u32 {
        self.current.items.len() as u32 - self.drawn
    }

    /// Items recorded in the open tick, drawn or not.
    pub fn recorded(&self) -> u32 {
        self.current.items.len() as u32
    }

    /// The range of items to draw now, marked drawn.
    pub fn take_pending(&mut self) -> std::ops::Range<u32> {
        let range = self.drawn..self.current.items.len() as u32;
        if !range.is_empty() {
            self.current.flushes += 1;
        }
        self.drawn = range.end;
        range
    }

    /// An item of the open tick.
    pub fn item(&self, index: u32) -> ItemOut<'_> {
        let cur = &self.current;
        let item = &cur.items[index as usize];
        ItemOut { index, desc: &item.desc, sections: cur.item_sections(item), tick: cur }
    }

    /// For each item of the last closed tick, the item of the tick before that it is, or
    /// [`NONE`] for a new one. Empty while a tick is open, and when it closed without pairing.
    pub fn pairs(&self) -> &[u32] {
        &self.pairs
    }

    pub fn stats(&self) -> Stats {
        self.stats
    }

    pub fn reset(&mut self) {
        self.current.clear(0);
        self.previous.clear(0);
        self.pairs.clear();
        self.have_previous = false;
        self.open = false;
        self.drawn = 0;
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn desc(kind: u32, task: u64, model: u64) -> ItemDesc {
        ItemDesc { kind, id: Identity { task, callback: 1, site: 2, model }, ..Default::default() }
    }

    #[test]
    fn records_in_order_and_hands_back_aligned_copies() {
        let mut s = Scene::new();
        s.tick_begin(1);
        let a = [1u8, 2, 3];
        let b = [9u8; 20];
        assert_eq!(s.record(&desc(3, 10, 100), [SectionIn { kind: 0, bytes: &a }, SectionIn { kind: 2, bytes: &b }]), Ok(0));
        assert_eq!(s.record(&desc(3, 10, 101), [SectionIn { kind: 0, bytes: &a }]), Ok(1));
        assert_eq!(s.pending(), 2);
        let r = s.take_pending();
        assert_eq!(r, 0..2);
        let item = s.item(0);
        let sections: Vec<_> = item.sections().collect();
        assert_eq!(sections, [(0, &a[..]), (2, &b[..])]);
        assert_eq!(sections[1].1.as_ptr() as usize % 16, 0);
        assert_eq!(s.pending(), 0);
        s.tick_end(true, true);
        let st = s.stats();
        assert_eq!(st.items, 2);
        assert_eq!(st.flushes, 1);
        assert_eq!(st.section_bytes[0], 6);
        assert_eq!(st.section_bytes[2], 20);
        assert_eq!(st.section_max[2], 20);
        assert_eq!(st.kind_items[3], 2);
        assert_eq!(st.new_items, 2);
    }

    #[test]
    fn pairs_by_identity_and_counts_changes() {
        let mut s = Scene::new();
        s.tick_begin(1);
        s.record(&desc(1, 10, 100), [SectionIn { kind: 2, bytes: &[1, 1] }]).unwrap();
        s.record(&desc(1, 10, 100), [SectionIn { kind: 2, bytes: &[2, 2] }]).unwrap();
        s.record(&desc(1, 11, 100), [SectionIn { kind: 2, bytes: &[3, 3] }]).unwrap();
        s.tick_end(true, true);
        s.tick_begin(2);
        // Same identity twice: the first pairs with the first, the second with the second.
        s.record(&desc(1, 10, 100), [SectionIn { kind: 2, bytes: &[1, 1] }]).unwrap();
        s.record(&desc(1, 10, 100), [SectionIn { kind: 2, bytes: &[2, 9] }]).unwrap();
        // A new one; task 11 is gone.
        s.record(&desc(1, 12, 100), [SectionIn { kind: 2, bytes: &[3, 3] }]).unwrap();
        s.tick_end(true, true);
        assert_eq!(s.pairs(), [0, 1, NONE]);
        let st = s.stats();
        assert_eq!(st.matched, 2);
        assert_eq!(st.new_items, 1);
        assert_eq!(st.gone, 1);
        assert_eq!(st.section_changed[2], 1);
    }

    #[test]
    fn refuses_without_a_tick_and_drops_an_unclosed_tick() {
        let mut s = Scene::new();
        assert_eq!(s.record(&desc(1, 1, 1), []), Err(Refused::NoTick));
        s.tick_begin(1);
        s.record(&desc(1, 1, 1), []).unwrap();
        // Never closed: the next tick pairs with nothing.
        s.tick_begin(2);
        s.record(&desc(1, 1, 1), []).unwrap();
        s.tick_end(true, true);
        assert_eq!(s.stats().matched, 0);
        assert_eq!(s.stats().refused, 1);
    }

    #[test]
    fn pairs_only_with_the_tick_just_before() {
        let mut s = Scene::new();
        for (number, expected) in [(1, NONE), (2, 0), (5, NONE), (6, 0)] {
            s.tick_begin(number);
            s.record(&desc(1, 10, 100), []).unwrap();
            s.tick_end(true, true);
            assert_eq!(s.pairs(), [expected], "tick {number}");
        }
    }

    #[test]
    fn a_tick_closed_without_pairing_still_pairs_with_the_next() {
        let mut s = Scene::new();
        s.tick_begin(1);
        s.record(&desc(1, 10, 100), []).unwrap();
        s.tick_end(false, false);
        assert_eq!(s.pairs(), [0u32; 0]);
        s.tick_begin(2);
        s.record(&desc(1, 10, 100), []).unwrap();
        s.tick_end(true, false);
        assert_eq!(s.pairs(), [0]);
        assert_eq!(s.stats().ticks, 2);
    }

    #[test]
    fn a_repeated_view_is_one() {
        let mut s = Scene::new();
        s.tick_begin(1);
        let v = [1.0f32; 12];
        let w = [2.0f32; 12];
        assert_eq!(s.view(&v), 0);
        assert_eq!(s.view(&v), 0);
        assert_eq!(s.view(&w), 1);
        assert_eq!(s.view(&v), 2);
        assert_eq!(s.views().len(), 3);
    }
}
