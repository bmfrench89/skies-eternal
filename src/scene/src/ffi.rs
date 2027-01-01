//! The C interface (`include/skies_scene.h`). One scene, used from the game's thread.

use crate::{ItemDesc, Scene, SectionIn, Stats};
use std::cell::{Cell, RefCell};
use std::ffi::{c_int, c_void};

/// `SkiesSceneSection`.
#[repr(C)]
pub struct CSection {
    kind: u32,
    size: u32,
    bytes: *const c_void,
}

/// `SkiesSceneItem`.
#[repr(C)]
pub struct CItem {
    index: u32,
    section_count: u32,
    desc: *const ItemDesc,
    sections: *const CSection,
}

type DrawFn = Option<unsafe extern "C" fn(item: *const CItem, user: *mut c_void)>;

thread_local! {
    static SCENE: RefCell<Scene> = RefCell::new(Scene::new());
    /// Set while a draw callback runs: the C side's drawing must not record.
    static DRAWING: Cell<bool> = const { Cell::new(false) };
    /// Records refused while drawing (the scene is borrowed then, so counted here).
    static REFUSED_DRAWING: Cell<u32> = const { Cell::new(0) };
}

#[no_mangle]
pub extern "C" fn skies_scene_tick_begin(tick: u32) {
    SCENE.with_borrow_mut(|s| s.tick_begin(tick));
}

#[no_mangle]
pub extern "C" fn skies_scene_tick_end(pairs: c_int, counts: c_int) {
    SCENE.with_borrow_mut(|s| s.tick_end(pairs != 0, counts != 0));
}

#[no_mangle]
pub extern "C" fn skies_scene_tick_open() -> i32 {
    SCENE.with_borrow(|s| s.is_open() as i32)
}

/// # Safety
/// `view` points to 12 floats.
#[no_mangle]
pub unsafe extern "C" fn skies_scene_view(view: *const f32) -> u32 {
    if view.is_null() {
        return u32::MAX;
    }
    let v = &*(view as *const [f32; 12]);
    SCENE.with_borrow_mut(|s| s.view(v))
}

/// # Safety
/// `desc` points to a description and `sections` to `count` sections whose bytes are
/// readable.
#[no_mangle]
pub unsafe extern "C" fn skies_scene_record(desc: *const ItemDesc, sections: *const CSection, count: u32) -> u32 {
    if DRAWING.get() {
        REFUSED_DRAWING.set(REFUSED_DRAWING.get() + 1);
        return u32::MAX;
    }
    if desc.is_null() {
        SCENE.with_borrow_mut(|s| s.note_refused());
        return u32::MAX;
    }
    let raw: &[CSection] = if count == 0 || sections.is_null() {
        &[]
    } else {
        std::slice::from_raw_parts(sections, count as usize)
    };
    let ins = raw.iter().map(|c| SectionIn {
        kind: c.kind,
        bytes: if c.size == 0 || c.bytes.is_null() {
            &[]
        } else {
            std::slice::from_raw_parts(c.bytes as *const u8, c.size as usize)
        },
    });
    SCENE.with_borrow_mut(|s| s.record(&*desc, ins).unwrap_or(u32::MAX))
}

/// # Safety
/// `draw` is called with pointers into the scene that are valid until it returns; it must
/// not call back into the scene except `skies_scene_record` (which is refused).
#[no_mangle]
pub unsafe extern "C" fn skies_scene_draw_pending(draw: DrawFn, user: *mut c_void) -> u32 {
    let Some(draw) = draw else { return 0 };
    if DRAWING.get() {
        return 0;
    }
    let range = SCENE.with_borrow_mut(|s| s.take_pending());
    let n = range.len() as u32;
    draw_items(range, draw, user);
    n
}

/// # Safety
/// As `skies_scene_draw_pending`; `items` points to `count` numbers of items of the open tick.
#[no_mangle]
pub unsafe extern "C" fn skies_scene_draw_items(items: *const u32, count: u32, draw: DrawFn, user: *mut c_void) -> u32 {
    let Some(draw) = draw else { return 0 };
    if DRAWING.get() || items.is_null() || count == 0 {
        return 0;
    }
    let recorded = SCENE.with_borrow(|s| s.recorded());
    let items = std::slice::from_raw_parts(items, count as usize);
    let known = items.iter().copied().filter(|&i| i < recorded);
    let n = known.clone().count() as u32;
    draw_items(known, draw, user);
    n
}

/// Hands items to `draw`, one after the other.
unsafe fn draw_items(
    items: impl Iterator<Item = u32>,
    draw: unsafe extern "C" fn(*const CItem, *mut c_void),
    user: *mut c_void,
) {
    DRAWING.set(true);
    let mut sections: Vec<CSection> = Vec::new();
    for index in items {
        // The borrow is held across the callback: the callback can only reach the scene
        // through skies_scene_record, which DRAWING turns away before it borrows.
        SCENE.with_borrow(|s| {
            let item = s.item(index);
            sections.clear();
            sections.extend(item.sections().map(|(kind, bytes)| CSection {
                kind,
                size: bytes.len() as u32,
                bytes: bytes.as_ptr() as *const c_void,
            }));
            let c = CItem {
                index,
                section_count: sections.len() as u32,
                desc: item.desc as *const ItemDesc,
                sections: sections.as_ptr(),
            };
            draw(&c, user);
        });
    }
    DRAWING.set(false);
}

#[no_mangle]
pub extern "C" fn skies_scene_pending() -> u32 {
    SCENE.with_borrow(|s| s.pending())
}

/// # Safety
/// `out` points to a `SkiesSceneStats`.
#[no_mangle]
pub unsafe extern "C" fn skies_scene_stats(out: *mut Stats) {
    if !out.is_null() {
        let mut stats = SCENE.with_borrow(|s| s.stats());
        stats.refused += REFUSED_DRAWING.get();
        *out = stats;
    }
}

/// # Safety
/// `previous` has room for `room` numbers.
#[no_mangle]
pub unsafe extern "C" fn skies_scene_pairs(previous: *mut u32, room: u32) -> u32 {
    SCENE.with_borrow(|s| {
        let pairs = s.pairs();
        if !previous.is_null() && room as usize >= pairs.len() {
            std::ptr::copy_nonoverlapping(pairs.as_ptr(), previous, pairs.len());
        }
        pairs.len() as u32
    })
}

#[no_mangle]
pub extern "C" fn skies_scene_reset() {
    SCENE.with_borrow_mut(|s| s.reset());
    REFUSED_DRAWING.set(0);
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::Identity;

    unsafe extern "C" fn count_draw(item: *const CItem, user: *mut c_void) {
        let total = &mut *(user as *mut u32);
        let item = &*item;
        let sections = std::slice::from_raw_parts(item.sections, item.section_count as usize);
        *total += sections.iter().map(|s| s.size).sum::<u32>();
        // Recording from inside a draw is refused.
        let d = ItemDesc::default();
        assert_eq!(skies_scene_record(&d, std::ptr::null(), 0), u32::MAX);
    }

    #[test]
    fn c_interface_round_trip() {
        skies_scene_reset();
        skies_scene_tick_begin(7);
        let bytes = [5u8; 33];
        let sec = CSection { kind: 3, size: 33, bytes: bytes.as_ptr() as *const c_void };
        let d = ItemDesc { kind: 2, id: Identity { task: 1, callback: 2, site: 3, model: 4 }, ..Default::default() };
        unsafe {
            assert_eq!(skies_scene_record(&d, &sec, 1), 0);
            let mut total = 0u32;
            assert_eq!(skies_scene_draw_pending(Some(count_draw), &mut total as *mut u32 as *mut c_void), 1);
            assert_eq!(total, 33);
            // Again by its number; one that isn't there is passed over.
            let items = [7u32, 0];
            assert_eq!(skies_scene_draw_items(items.as_ptr(), 2, Some(count_draw), &mut total as *mut u32 as *mut c_void), 1);
            assert_eq!(total, 66);
        }
        skies_scene_tick_end(1, 1);
        let mut st = Stats::default();
        unsafe { skies_scene_stats(&mut st) };
        assert_eq!(st.items, 1);
        assert_eq!(st.section_bytes[3], 33);
        assert_eq!(st.refused, 2); // count_draw tries to record each time
        let mut pairs = [7u32; 2];
        unsafe {
            assert_eq!(skies_scene_pairs(pairs.as_mut_ptr(), 0), 1);
            assert_eq!(pairs, [7, 7]);
            assert_eq!(skies_scene_pairs(pairs.as_mut_ptr(), 2), 1);
        }
        assert_eq!(pairs, [crate::NONE, 7]);
    }

    #[test]
    fn layouts_match_the_header() {
        // SkiesSceneIdentity: 4 x u64; SkiesSceneItemDesc: 2 x u32, identity, u64, 12 x f32, u32
        // (and 4 bytes to a multiple of 8).
        assert_eq!(std::mem::size_of::<Identity>(), 32);
        assert_eq!(std::mem::size_of::<ItemDesc>(), 104);
        assert_eq!(std::mem::size_of::<CSection>(), 16);
        assert_eq!(std::mem::size_of::<CItem>(), 24);
    }
}
