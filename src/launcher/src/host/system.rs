//! What the launcher calls of SDL, aurora, Android and the port, as safe functions. The C side is
//! `c/host_layer.cpp`, which says more of each `skies_host_*`: change one, change the other.
//!
//! Everything here but the log, `Fingers`' queue and the imports is for the main thread: the one that
//! runs `entry::skies_launcher_run`.

use crate::imgui::Point;
use crate::screen::FontFiles;
use std::ffi::{c_char, c_int, c_uchar, c_ulong, c_void, CStr, CString};
use std::marker::PhantomData;
use std::sync::atomic::AtomicBool;
use std::sync::{Mutex, PoisonError};

/// A string as the C side takes it.
#[repr(C)]
#[derive(Clone, Copy)]
struct Text<'a> {
    data: *const u8,
    size: usize,
    bytes: PhantomData<&'a [u8]>,
}

impl<'a> Text<'a> {
    fn new(bytes: &'a [u8]) -> Text<'a> {
        Text { data: bytes.as_ptr(), size: bytes.len(), bytes: PhantomData }
    }

    /// # Safety
    /// `data` points at `size` bytes.
    unsafe fn bytes(self) -> &'a [u8] {
        std::slice::from_raw_parts(self.data, self.size)
    }
}

#[repr(C)]
struct RawLook {
    _private: [u8; 0],
}

#[repr(C)]
struct RawFingerWatch {
    _private: [u8; 0],
}

#[repr(C)]
struct TextureWork<'a> {
    gamecube: Text<'a>,
    dreamcast: *const Text<'a>,
    dreamcast_count: usize,
    folder: Text<'a>,
    cancelled: *const AtomicBool,
    context: *const c_void,
    dcaudio: unsafe extern "C" fn(*const c_void, *const Text, usize, *const c_void, *mut c_void) -> c_int,
    progress: unsafe extern "C" fn(*const c_void, f32, *const c_char),
}

#[repr(C)]
struct TextureResult {
    originals: c_int,
    full_size: c_int,
    faces: c_int,
    clouds: c_int,
    pose: bool,
    error: *mut c_char,
}

/// src/features/language/disc_import.h's `SkiesDiscImportResult`.
#[repr(C)]
struct DiscImportResult {
    files: c_int,
    bytes: u64,
    cancelled: c_int,
    error: [u8; 256],
}

extern "C" {
    fn skies_host_free(string: *mut c_char);
    fn skies_host_log(level: c_int, line: Text);
    fn skies_host_base_folder() -> *const c_char;
    fn skies_host_home_folder() -> *const c_char;
    fn skies_host_documents_folder() -> *const c_char;
    fn skies_host_opens(address: *const c_char) -> bool;
    fn skies_host_open_url(url: *const c_char) -> *mut c_char;
    fn skies_host_show_dialog(
        kind: Dialog,
        context: *mut c_void,
        answered: unsafe extern "C" fn(*mut c_void, *const *const c_char, *const c_char),
    );
    fn skies_host_update(context: *mut c_void, key: unsafe extern "C" fn(*mut c_void, c_int)) -> bool;
    /// src/devtools/capture.cpp.
    fn skies_capture_screen(path: *const c_char) -> c_int;
    fn skies_host_begin_frame() -> bool;
    fn skies_host_end_frame();
    fn skies_host_shaders_queued() -> u32;
    fn skies_host_pixel_density() -> f32;
    fn skies_host_window_size(width: *mut c_int, height: *mut c_int);
    fn skies_host_set_window_size(width: c_int, height: c_int);
    fn skies_host_is_fullscreen() -> bool;
    fn skies_host_set_fullscreen(on: bool);
    fn skies_host_add_texture(width: u32, height: u32, rgba: *const u8) -> u64;
    fn skies_host_opens_as_disc(path: *const c_char) -> bool;
    fn skies_host_keep_look() -> *mut RawLook;
    fn skies_host_give_back_look(kept: *mut RawLook);
    fn skies_host_set_navigation(on: bool);
    fn skies_host_key_name(scancode: c_int) -> *const c_char;
    fn skies_host_any_key_held() -> bool;
    fn skies_host_shift_held() -> bool;
    fn skies_host_dark() -> bool;
    fn skies_host_select_held() -> bool;
    fn skies_host_start_pads();
    fn skies_host_pad_name() -> *const c_char;
    fn skies_host_pad_type() -> c_int;
    fn skies_host_pad_label(button: c_int) -> c_int;
    fn skies_host_pad_button_held() -> c_int;
    fn skies_host_watch_fingers(
        context: *const c_void,
        finger: unsafe extern "C" fn(*const c_void, *const Finger),
    ) -> *mut RawFingerWatch;
    fn skies_host_unwatch_fingers(watch: *mut RawFingerWatch);
    fn skies_host_ticks() -> u64;
    fn skies_host_display_size() -> Point;
    fn skies_host_touch_point(at: Point);
    fn skies_host_touch_press(down: bool);
    fn skies_host_scrollbar_pages(pages: bool) -> bool;
    fn skies_host_scrollbar_at(at: Point, inward: f32, outward: f32, x: *mut f32) -> bool;
    fn skies_host_scrollable_at(at: Point, scroll: *mut f32) -> u32;
    fn skies_host_scroll(id: u32, y: f32, reached: *mut f32) -> bool;
    fn skies_host_activity_text(method: *const c_char, argument: *const c_char) -> *mut c_char;
    fn skies_host_activity_asks(method: *const c_char) -> bool;
    fn skies_host_activity_do(method: *const c_char);
    fn skies_host_library_folder() -> *mut c_char;
    fn skies_host_texture_line(lines: *const c_void, line: Text);
    fn skies_host_texture_error(error: *mut c_void, why: Text);
    fn skies_host_import_textures(work: *const TextureWork) -> TextureResult;

    // src/host/platform.h
    fn skies_user_folder() -> *const c_char;
    fn skies_portable() -> c_int;
    fn skies_handheld() -> c_int;
    fn skies_steam_deck() -> c_int;
    fn skies_font_check(path: *const c_char) -> c_int;
    fn skies_bundled_mods_install(scripts_folder: *const c_char);
    fn skies_renderer_started();
    fn skies_png_rgba(png: *const u8, size: c_ulong, width: *mut u32, height: *mut u32) -> *mut u8;
    // src/features/options/options.h
    fn skies_option_live(name: *const c_char) -> c_int;
    // src/features/language/disc_source.h and disc_import.h
    fn skies_disc_check(id: *const c_char, path: *const c_char) -> c_int;
    fn skies_language_chinese_check(path: *const c_char) -> c_int;
    fn skies_disc_import_version(path: *const c_char) -> c_int;
    fn skies_disc_import_name(id: *const c_char) -> *const c_char;
    fn skies_disc_import(
        id: *const c_char,
        from: *const c_char,
        to: *const c_char,
        progress: unsafe extern "C" fn(*mut c_void, f32) -> c_int,
        context: *mut c_void,
        result: *mut DiscImportResult,
    ) -> c_int;
    // src/features/controls/controls.h
    fn skies_controls_apply_default();
    fn skies_controls_use_layout(layout: c_int);
    fn skies_controls_layout_in_use() -> c_int;
    fn skies_controls_key(control: c_int) -> c_int;
    fn skies_controls_set_key(control: c_int, scancode: c_int);
    fn skies_controls_button_settable(control: c_int) -> c_int;
    fn skies_controls_button(control: c_int) -> c_int;
    fn skies_controls_set_button(control: c_int, button: c_int);
    fn skies_controls_reset_controller();
    fn skies_controls_save();

    // Built into the game (cmake/SkiesLink.cmake).
    static skies_eternal_logo_png: [c_uchar; 0];
    static skies_eternal_logo_png_size: c_ulong;
    static skies_launcher_fredoka_medium_ttf: [c_uchar; 0];
    static skies_launcher_fredoka_medium_ttf_size: c_ulong;
    static skies_launcher_fredoka_semibold_ttf: [c_uchar; 0];
    static skies_launcher_fredoka_semibold_ttf_size: c_ulong;
    static skies_launcher_letters_ttf: [c_uchar; 0];
    static skies_launcher_letters_ttf_size: c_ulong;
    static skies_launcher_fell_ttf: [c_uchar; 0];
    static skies_launcher_fell_ttf_size: c_ulong;
    static skies_changelog_md: [c_uchar; 0];
    static skies_changelog_md_size: c_ulong;
    static skies_version: [c_char; 0];
}

/// Up to a zero, which no path or setting holds.
fn c_string(bytes: &[u8]) -> CString {
    let end = bytes.iter().position(|c| *c == 0).unwrap_or(bytes.len());
    CString::new(&bytes[..end]).unwrap_or_default()
}

/// A C string's bytes, none for a null.
///
/// # Safety
/// It is null or ends in a zero.
unsafe fn from_c(string: *const c_char) -> Option<Vec<u8>> {
    (!string.is_null()).then(|| CStr::from_ptr(string).to_bytes().to_vec())
}

/// The same, of one that is ours to free.
///
/// # Safety
/// It is null or from `strdup`.
unsafe fn take_c(string: *mut c_char) -> Option<Vec<u8>> {
    let bytes = from_c(string);
    skies_host_free(string);
    bytes
}

// SAFETY of the calls from here on: each takes what the C side says it takes, strings end in a zero
// where it needs one and outlive the call, and what it gives back is copied before anything else
// can change it. Callbacks get the context they were registered with.

#[derive(Clone, Copy)]
#[repr(i32)]
pub enum Level {
    Info = 1,
    Warning = 2,
    Error = 3,
}

pub fn write_log(level: Level, line: impl AsRef<[u8]>) {
    let line = line.as_ref();
    if cfg!(test) {
        // The tests are not linked with the game.
        eprintln!("{}", show(line));
    } else {
        unsafe { skies_host_log(level as c_int, Text::new(line)) }
    }
}

/// Logs a line at a level, formatted.
macro_rules! log {
    ($level:ident, $($line:tt)*) => {
        $crate::host::system::write_log($crate::host::system::Level::$level, format!($($line)*))
    };
}
pub(crate) use log;

/// A path for a message or the log.
pub fn show(bytes: &[u8]) -> std::borrow::Cow<'_, str> {
    String::from_utf8_lossy(bytes)
}

// ---- What is built in -------------------------------------------------------------------------

/// # Safety
/// `data` is a constant of `size` bytes.
unsafe fn built_in(data: *const [c_uchar; 0], size: c_ulong) -> &'static [u8] {
    std::slice::from_raw_parts(data.cast(), size as usize)
}

pub fn font_files() -> FontFiles {
    unsafe {
        FontFiles {
            fredoka_medium: built_in(
                &raw const skies_launcher_fredoka_medium_ttf,
                skies_launcher_fredoka_medium_ttf_size,
            ),
            fredoka_semibold: built_in(
                &raw const skies_launcher_fredoka_semibold_ttf,
                skies_launcher_fredoka_semibold_ttf_size,
            ),
            letters: built_in(&raw const skies_launcher_letters_ttf, skies_launcher_letters_ttf_size),
            fell: built_in(&raw const skies_launcher_fell_ttf, skies_launcher_fell_ttf_size),
        }
    }
}

/// CHANGELOG.md.
pub fn changelog() -> String {
    show(unsafe { built_in(&raw const skies_changelog_md, skies_changelog_md_size) }).into_owned()
}

/// This build's version: "v1.2.0", or git describe's.
pub fn version() -> String {
    unsafe { CStr::from_ptr((&raw const skies_version).cast()) }.to_string_lossy().into_owned()
}

/// RGBA, a row after a row from the top.
pub struct Picture {
    pub width: usize,
    pub height: usize,
    pub rgba: Vec<u8>,
}

/// The Eternal logo, as large as the title screen uses it.
pub fn logo() -> Option<Picture> {
    let (mut width, mut height) = (0, 0);
    unsafe {
        let png = (&raw const skies_eternal_logo_png).cast();
        let pixels = skies_png_rgba(png, skies_eternal_logo_png_size, &mut width, &mut height);
        if pixels.is_null() {
            return None;
        }
        let (width, height) = (width as usize, height as usize);
        let rgba = std::slice::from_raw_parts(pixels, width * height * 4).to_vec();
        skies_host_free(pixels.cast());
        Some(Picture { width, height, rgba })
    }
}

/// Gives a picture to the renderer: its `ImTextureID`.
pub fn add_texture(picture: &Picture) -> u64 {
    assert_eq!(picture.rgba.len(), picture.width * picture.height * 4);
    unsafe { skies_host_add_texture(picture.width as u32, picture.height as u32, picture.rgba.as_ptr()) }
}

// ---- Files and folders ------------------------------------------------------------------------

/// The port's own folder, ending in a separator, or empty.
pub fn user_folder() -> Vec<u8> {
    unsafe { from_c(skies_user_folder()) }.unwrap_or_default()
}
/// The program's folder when this is the portable download, which keeps everything in it
/// (docs/portable.md).
pub fn portable_folder() -> Option<Vec<u8>> {
    if unsafe { skies_portable() } != 0 { base_folder() } else { None }
}
/// Beside the game, ending in a separator (Resources in a Mac app).
pub fn base_folder() -> Option<Vec<u8>> {
    unsafe { from_c(skies_host_base_folder()) }
}
pub fn home_folder() -> Option<Vec<u8>> {
    unsafe { from_c(skies_host_home_folder()) }
}
pub fn documents_folder() -> Option<Vec<u8>> {
    unsafe { from_c(skies_host_documents_folder()) }
}

/// Whether SDL opens it, a content:// address too.
pub fn opens(address: &[u8]) -> bool {
    unsafe { skies_host_opens(c_string(address).as_ptr()) }
}

pub fn open_url(url: &[u8]) {
    if let Some(why) = unsafe { take_c(skies_host_open_url(c_string(url).as_ptr())) } {
        log!(Warning, "could not open {}: {}", show(url), show(&why));
    }
}

#[derive(Clone, Copy, Debug)]
#[repr(i32)]
pub enum Dialog {
    Folder = 0,
    /// The game's disc.
    Disc = 1,
    /// The European or Japanese disc, or an import of it.
    SecondDisc = 2,
    Font = 3,
    MemoryCard = 4,
    /// Dreamcast discs, one or more.
    DreamcastDiscs = 5,
    AnyFile = 6,
}

type Answer = Box<dyn FnOnce(Vec<Vec<u8>>) + Send>;

unsafe extern "C" fn dialog_answered(context: *mut c_void, files: *const *const c_char, error: *const c_char) {
    let answer = Box::from_raw(context.cast::<Answer>());
    if files.is_null() {
        log!(Warning, "the file dialog failed: {}", show(&from_c(error).unwrap_or_default()));
        return;
    }
    let picked: Vec<Vec<u8>> = (0..).map_while(|i| from_c(*files.add(i))).collect();
    if !picked.is_empty() {
        answer(picked);
    }
}

/// Opens a file or folder dialog. `answer` gets what the player picked, at least one, perhaps on
/// another thread; a cancelled or failed dialog gives it nothing.
pub fn show_dialog(dialog: Dialog, answer: impl FnOnce(Vec<Vec<u8>>) + Send + 'static) {
    let answer: Answer = Box::new(answer);
    unsafe { skies_host_show_dialog(dialog, Box::into_raw(Box::new(answer)).cast(), dialog_answered) }
}

pub fn install_bundled_mods(scripts_folder: &[u8]) {
    unsafe { skies_bundled_mods_install(c_string(scripts_folder).as_ptr()) }
}

/// Whether it reads as the console's font.
pub fn is_font(path: &[u8]) -> bool {
    unsafe { skies_font_check(c_string(path).as_ptr()) != 0 }
}

// ---- Discs --------------------------------------------------------------------------------------

/// A second disc, by its game id (disc_source.h's `SKIES_DISC_*`).
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub enum DiscId {
    European,
    Japanese,
}

impl DiscId {
    fn id(self) -> &'static CStr {
        match self {
            DiscId::European => c"GEAP8P",
            DiscId::Japanese => c"GEAJ8P",
        }
    }
}

/// disc_import.h's `SKIES_DISC_IMPORT_VERSION`, which c/host_layer.cpp checks.
pub const DISC_IMPORT_VERSION: i32 = 1;

/// Whether the game's own disc reader opens the image.
pub fn opens_as_disc(path: &[u8]) -> bool {
    unsafe { skies_host_opens_as_disc(c_string(path).as_ptr()) }
}
/// Whether the image is that disc. Read through SDL, so a content:// address does.
pub fn is_disc(id: DiscId, path: &[u8]) -> bool {
    unsafe { skies_disc_check(id.id().as_ptr(), c_string(path).as_ptr()) != 0 }
}
/// Whether the image, a Japanese disc, is its fan translation into Chinese (language.h).
pub fn is_chinese_disc(path: &[u8]) -> bool {
    unsafe { skies_language_chinese_check(c_string(path).as_ptr()) != 0 }
}
/// The version of the import at `path`, 0 for a disc image.
pub fn disc_import_version(path: &[u8]) -> i32 {
    unsafe { skies_disc_import_version(c_string(path).as_ptr()) }
}
/// The import's file name in its folder.
pub fn disc_import_name(id: DiscId) -> Vec<u8> {
    unsafe { from_c(skies_disc_import_name(id.id().as_ptr())) }.unwrap_or_default()
}

pub enum DiscImported {
    Made { files: i32, bytes: u64 },
    Cancelled,
    Failed(String),
}

/// Copies what the port uses of the disc at `from` to `to`. `progress` is told how far it is, 0 to
/// 1, and stops it by answering false. Takes some seconds; any thread.
pub fn import_disc<P: Fn(f32) -> bool>(id: DiscId, from: &[u8], to: &[u8], progress: P) -> DiscImported {
    unsafe extern "C" fn tell<P: Fn(f32) -> bool>(context: *mut c_void, part: f32) -> c_int {
        c_int::from((*context.cast::<P>().cast_const())(part))
    }
    let mut result = DiscImportResult { files: 0, bytes: 0, cancelled: 0, error: [0; 256] };
    let made = unsafe {
        let (from, to) = (c_string(from), c_string(to));
        let context = (&raw const progress).cast_mut().cast();
        skies_disc_import(id.id().as_ptr(), from.as_ptr(), to.as_ptr(), tell::<P>, context, &mut result)
    };
    if made != 0 {
        DiscImported::Made { files: result.files, bytes: result.bytes }
    } else if result.cancelled != 0 {
        DiscImported::Cancelled
    } else {
        let error: Vec<u8> = result.error.iter().take_while(|c| **c != 0).copied().collect();
        DiscImported::Failed(show(&error).into_owned())
    }
}

/// What the Dreamcast texture import made (dreamcast_textures.h): files in each folder.
pub struct Textures {
    pub originals: i32,
    pub full_size: i32,
    pub faces: i32,
    pub clouds: i32,
    /// The smoking victory pose's files were on the discs.
    pub pose: bool,
}

/// How the texture import runs dcaudio and tells how far it is, on the thread that imports.
pub trait TextureHost {
    /// Runs dcaudio with these arguments, giving `line` each line it prints: its exit status, or why
    /// it did not run.
    fn dcaudio(&self, args: &[Vec<u8>], line: &mut dyn FnMut(&[u8])) -> Result<i32, String>;
    /// From 0 to 1, and what it is doing.
    fn progress(&self, part: f32, doing: &str);
    /// Checked between files.
    fn cancelled(&self) -> &AtomicBool;
}

/// Makes the texture pack in `folder` from the GameCube's disc and the Dreamcast's. Takes some
/// seconds; any thread.
pub fn import_textures<H: TextureHost>(
    gamecube: &[u8],
    dreamcast: &[Vec<u8>],
    folder: &[u8],
    host: &H,
) -> Result<Textures, String> {
    unsafe extern "C" fn dcaudio<H: TextureHost>(
        context: *const c_void,
        args: *const Text,
        count: usize,
        lines: *const c_void,
        error: *mut c_void,
    ) -> c_int {
        let args: Vec<Vec<u8>> = (0..count).map(|i| (*args.add(i)).bytes().to_vec()).collect();
        let mut line = |line: &[u8]| skies_host_texture_line(lines, Text::new(line));
        match (*context.cast::<H>()).dcaudio(&args, &mut line) {
            Ok(status) => status,
            Err(why) => {
                skies_host_texture_error(error, Text::new(why.as_bytes()));
                -1
            }
        }
    }
    unsafe extern "C" fn progress<H: TextureHost>(context: *const c_void, part: f32, doing: *const c_char) {
        (*context.cast::<H>()).progress(part, &CStr::from_ptr(doing).to_string_lossy());
    }
    let dreamcast: Vec<Text> = dreamcast.iter().map(|disc| Text::new(disc)).collect();
    let work = TextureWork {
        gamecube: Text::new(gamecube),
        dreamcast: dreamcast.as_ptr(),
        dreamcast_count: dreamcast.len(),
        folder: Text::new(folder),
        cancelled: host.cancelled(),
        context: (&raw const *host).cast(),
        dcaudio: dcaudio::<H>,
        progress: progress::<H>,
    };
    let made = unsafe { skies_host_import_textures(&work) };
    match unsafe { take_c(made.error) } {
        Some(why) => Err(show(&why).into_owned()),
        None => Ok(Textures {
            originals: made.originals,
            full_size: made.full_size,
            faces: made.faces,
            clouds: made.clouds,
            pose: made.pose,
        }),
    }
}

// ---- The window and the frame --------------------------------------------------------------------

/// Android, or a Steam Deck.
pub fn handheld() -> bool {
    unsafe { skies_handheld() != 0 }
}
pub fn steam_deck() -> bool {
    unsafe { skies_steam_deck() != 0 }
}

/// Takes in what happened since the last call, giving `key` the SDL scancode of each key pressed.
/// False when the player closed the window.
pub fn update<K: FnMut(i32)>(mut key: K) -> bool {
    unsafe extern "C" fn pressed<K: FnMut(i32)>(context: *mut c_void, scancode: c_int) {
        (*context.cast::<K>())(scancode);
    }
    unsafe { skies_host_update((&raw mut key).cast(), pressed::<K>) }
}
/// False when the window can't be drawn in now (minimized, say).
pub fn begin_frame() -> bool {
    unsafe { skies_host_begin_frame() }
}
/// Saves the window as the frame just ended drew it, as a PNG, before the next begins. False, having logged why, when it can't.
pub fn capture(path: &[u8]) -> bool {
    unsafe { skies_capture_screen(c_string(path).as_ptr()) != 0 }
}
pub fn end_frame() {
    unsafe { skies_host_end_frame() }
}
/// The chosen renderer shows frames (src/features/graphics/render_options.cpp).
pub fn renderer_started() {
    unsafe { skies_renderer_started() }
}
pub fn shaders_queued() -> u32 {
    unsafe { skies_host_shaders_queued() }
}
/// Whether the game takes a change of the flag's option while it runs.
pub fn option_live(flag: &str) -> bool {
    unsafe { skies_option_live(c_string(flag.as_bytes()).as_ptr()) != 0 }
}
/// Pixels a point of the window, if the system says.
pub fn pixel_density() -> Option<f32> {
    let density = unsafe { skies_host_pixel_density() };
    (density > 0.0).then_some(density)
}
pub fn window_size() -> (i32, i32) {
    let (mut width, mut height) = (0, 0);
    unsafe { skies_host_window_size(&mut width, &mut height) };
    (width, height)
}
pub fn set_window_size(width: i32, height: i32) {
    unsafe { skies_host_set_window_size(width, height) }
}
pub fn is_fullscreen() -> bool {
    unsafe { skies_host_is_fullscreen() }
}
/// SDL's full screen with no display mode chosen: the borderless kind at the desktop's resolution.
pub fn set_fullscreen(on: bool) {
    unsafe { skies_host_set_fullscreen(on) }
}

/// The style and flags the game's own windows use, given back when this is dropped.
pub struct KeptLook(*mut RawLook);

impl KeptLook {
    pub fn keep() -> KeptLook {
        KeptLook(unsafe { skies_host_keep_look() })
    }
}

impl Drop for KeptLook {
    fn drop(&mut self) {
        unsafe { skies_host_give_back_look(self.0) }
    }
}

/// Whether the keys and the controller move round ImGui's windows.
pub fn set_navigation(on: bool) {
    unsafe { skies_host_set_navigation(on) }
}

// ---- Keys and controllers --------------------------------------------------------------------------

/// SDL's name for a key, or empty.
pub fn key_name(scancode: i32) -> String {
    show(&unsafe { from_c(skies_host_key_name(scancode)) }.unwrap_or_default()).into_owned()
}
pub fn any_key_held() -> bool {
    unsafe { skies_host_any_key_held() }
}
/// Whether the system's look is its dark one (SDL's system theme; false where it can't say).
pub fn dark() -> bool {
    unsafe { skies_host_dark() }
}
pub fn shift_held() -> bool {
    unsafe { skies_host_shift_held() }
}
/// Any controller's Select (View on a Steam Deck, Back on an Xbox pad).
pub fn select_held() -> bool {
    unsafe { skies_host_select_held() }
}

/// Controller 1.
pub mod pad {
    use super::*;

    /// Loads the player's keys and buttons, or the port's own where none are saved. The game's own
    /// start then finds them loaded.
    pub fn start() {
        unsafe {
            skies_host_start_pads();
            skies_controls_apply_default();
        }
    }
    /// Its name, or empty with none.
    pub fn name() -> String {
        show(&unsafe { from_c(skies_host_pad_name()) }.unwrap_or_default()).into_owned()
    }
    /// Its `SDL_GamepadType`, 0 for unknown.
    pub fn kind() -> i32 {
        unsafe { skies_host_pad_type() }
    }
    /// The `SDL_GamepadButtonLabel` on one of its buttons, 0 for unknown.
    pub fn label(button: i32) -> i32 {
        unsafe { skies_host_pad_label(button) }
    }
    /// The button it holds.
    pub fn held() -> Option<i32> {
        let button = unsafe { skies_host_pad_button_held() };
        (button >= 0).then_some(button)
    }

    // The bindings (src/features/controls/controls.h), by `SKIES_CONTROL_*`.

    pub fn key(control: usize) -> Option<i32> {
        let key = unsafe { skies_controls_key(control as c_int) };
        (key >= 0).then_some(key)
    }
    pub fn button(control: usize) -> Option<i32> {
        let button = unsafe { skies_controls_button(control as c_int) };
        (button >= 0).then_some(button)
    }
    pub fn takes_button(control: usize) -> bool {
        unsafe { skies_controls_button_settable(control as c_int) != 0 }
    }
    pub fn layout() -> Option<usize> {
        usize::try_from(unsafe { skies_controls_layout_in_use() }).ok()
    }
    pub fn set_key(control: usize, scancode: i32) {
        unsafe {
            skies_controls_set_key(control as c_int, scancode);
            skies_controls_save();
        }
    }
    pub fn set_button(control: usize, button: i32) {
        unsafe {
            skies_controls_set_button(control as c_int, button);
            skies_controls_save();
        }
    }
    pub fn use_layout(layout: usize) {
        unsafe {
            skies_controls_use_layout(layout as c_int);
            skies_controls_save();
        }
    }
    pub fn reset_controller() {
        unsafe {
            skies_controls_reset_controller();
            skies_controls_save();
        }
    }
}

// ---- Fingers -----------------------------------------------------------------------------------------

/// `Finger::phase`.
pub const FINGER_DOWN: i32 = 0;
pub const FINGER_MOVED: i32 = 1;
pub const FINGER_UP: i32 = 2;

/// A finger on a touch screen.
#[repr(C)]
#[derive(Clone, Copy, Debug)]
pub struct Finger {
    pub id: u64,
    /// Nanoseconds, on `ticks`' clock.
    pub time: u64,
    /// From 0 to 1 across the window.
    pub x: f32,
    pub y: f32,
    pub phase: i32,
}

type FingerQueue = Mutex<Vec<Finger>>;

/// Collects the finger events as they come (on Android from the UI thread), so none is missed
/// however quick the tap.
pub struct Fingers {
    /// Boxed: the watch holds its address.
    queue: Box<FingerQueue>,
    watch: *mut RawFingerWatch,
}

impl Fingers {
    pub fn watch() -> Fingers {
        unsafe extern "C" fn came(context: *const c_void, finger: *const Finger) {
            let queue = &*context.cast::<FingerQueue>();
            queue.lock().unwrap_or_else(PoisonError::into_inner).push(*finger);
        }
        let queue = Box::new(FingerQueue::default());
        let watch = unsafe { skies_host_watch_fingers((&raw const *queue).cast(), came) };
        Fingers { queue, watch }
    }

    /// Those since the last call.
    pub fn take(&self) -> Vec<Finger> {
        std::mem::take(&mut *self.queue.lock().unwrap_or_else(PoisonError::into_inner))
    }
}

impl Drop for Fingers {
    fn drop(&mut self) {
        unsafe { skies_host_unwatch_fingers(self.watch) }
    }
}

/// Nanoseconds since SDL started.
pub fn ticks() -> u64 {
    unsafe { skies_host_ticks() }
}

/// ImGui's mouse and windows, between frames, as a finger uses them.
pub mod touch_mouse {
    use super::*;

    pub fn display_size() -> Point {
        unsafe { skies_host_display_size() }
    }
    pub fn point(at: Point) {
        unsafe { skies_host_touch_point(at) }
    }
    pub fn press(down: bool) {
        unsafe { skies_host_touch_press(down) }
    }
    /// Whether pressing a scrollbar beside its grab pages (ImGui's mouse default) or brings the grab
    /// there. What it was.
    pub fn set_scrollbar_pages(pages: bool) -> bool {
        unsafe { skies_host_scrollbar_pages(pages) }
    }
    /// The centre line of the front-most vertical scrollbar at the point, whose touch area is
    /// `inward` wider towards the content and `outward` the other way.
    pub fn scrollbar_at(at: Point, inward: f32, outward: f32) -> Option<f32> {
        let mut x = 0.0;
        unsafe { skies_host_scrollbar_at(at, inward, outward, &mut x) }.then_some(x)
    }
    /// The window a drag at the point scrolls, and how far down it is.
    pub fn scrollable_at(at: Point) -> Option<(u32, f32)> {
        let mut scroll = 0.0;
        let id = unsafe { skies_host_scrollable_at(at, &mut scroll) };
        (id != 0).then_some((id, scroll))
    }
    /// Scrolls the window as near to `y` as it goes: where that is.
    pub fn scroll(id: u32, y: f32) -> Option<f32> {
        let mut reached = 0.0;
        unsafe { skies_host_scroll(id, y, &mut reached) }.then_some(reached)
    }
}

// ---- Android -------------------------------------------------------------------------------------------

/// SkiesActivity's methods (platforms/android). Elsewhere they answer nothing.
pub mod activity {
    use super::*;

    fn text(method: &CStr, argument: Option<&[u8]>) -> Option<Vec<u8>> {
        let argument = argument.map(c_string);
        let argument = argument.as_ref().map_or(std::ptr::null(), |argument| argument.as_ptr());
        unsafe { take_c(skies_host_activity_text(method.as_ptr(), argument)) }.filter(|text| !text.is_empty())
    }

    /// A picked document's name as the system's picker shows it, when its provider will say.
    pub fn document_name(address: &[u8]) -> Option<Vec<u8>> {
        text(c"documentName", Some(address))
    }
    /// The path on the device of a picked document, when it has one (a cloud app's has none).
    pub fn document_path(address: &[u8]) -> Option<Vec<u8>> {
        text(c"documentPath", Some(address))
    }
    /// Whether the game may read any file by path: Android's All files access. Folders, a Dolphin
    /// card and the Dreamcast discs are read by path, so picking them needs it.
    pub fn all_files_access() -> bool {
        unsafe { skies_host_activity_asks(c"allFilesAccess".as_ptr()) }
    }
    /// Opens Android's settings page for it.
    pub fn ask_all_files_access() {
        unsafe { skies_host_activity_do(c"askAllFilesAccess".as_ptr()) }
    }
    /// Opens the system's share sheet with the log and the last crash's report.
    pub fn share_log() {
        unsafe { skies_host_activity_do(c"shareLog".as_ptr()) }
    }
    /// Opens the system's folder picker. False when it won't.
    pub fn pick_folder() -> bool {
        unsafe { skies_host_activity_asks(c"pickFolder".as_ptr()) }
    }
    /// The folder picked, once; "?" and more when it has no path.
    pub fn take_picked_folder() -> Option<Vec<u8>> {
        text(c"takePickedFolder", None)
    }
    /// The app's native library folder, where libmain.so is, ending in a separator.
    pub fn library_folder() -> Option<Vec<u8>> {
        unsafe { take_c(skies_host_library_folder()) }
    }
}
