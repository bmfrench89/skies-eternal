//! The C interface (`include/skies_traffic.h`), used from the game's thread.

use crate::Traffic;
use std::cell::RefCell;
use std::ffi::c_char;

const BUILT_IN: &str = include_str!("../lanes.txt");

/// `SkiesTrafficShip`.
#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Ship {
    pub part: u32,
    pub kind: u32,
    pub vessel: u32,
    pub x: f32,
    pub y: f32,
    pub z: f32,
    pub pitch: i32,
    pub heading: i32,
    pub bank: i32,
    pub presence: f32,
}

thread_local! {
    static TRAFFIC: RefCell<Option<Traffic>> = const { RefCell::new(None) };
}

/// # Safety
/// `text` is null or `length` bytes; `error` is null or `error_size` bytes to write to.
#[no_mangle]
pub unsafe extern "C" fn skies_traffic_load(
    text: *const c_char,
    length: u32,
    density: f32,
    error: *mut c_char,
    error_size: u32,
) -> i32 {
    let read = if text.is_null() {
        Traffic::new(BUILT_IN, density)
    } else {
        std::str::from_utf8(std::slice::from_raw_parts(text.cast(), length as usize))
            .map_err(|_| "not a text file".to_string())
            .and_then(|text| Traffic::new(text, density))
    };
    match read {
        Ok(traffic) => {
            let count = traffic.count() as i32;
            TRAFFIC.set(Some(traffic));
            count
        }
        Err(why) => {
            if !error.is_null() && error_size > 0 {
                let kept = why.len().min(error_size as usize - 1);
                std::ptr::copy_nonoverlapping(why.as_ptr(), error.cast(), kept);
                *error.add(kept) = 0;
            }
            -1
        }
    }
}

/// # Safety
/// `centre` points to three floats, `ships` to room for `max`.
#[no_mangle]
pub unsafe extern "C" fn skies_traffic_near(
    ticks: f64,
    hidden: Option<extern "C" fn(u32) -> f32>,
    centre: *const f32,
    range: f32,
    ships: *mut Ship,
    max: u32,
) -> u32 {
    let centre = *(centre as *const [f32; 3]);
    TRAFFIC.with_borrow(|traffic| {
        let Some(traffic) = traffic else { return 0 };
        let found = traffic.near(ticks, centre, range, |flag| hidden.map_or(0.0, |hidden| hidden(flag)));
        let count = found.len().min(max as usize);
        std::ptr::copy_nonoverlapping(found.as_ptr(), ships, count);
        count as u32
    })
}
