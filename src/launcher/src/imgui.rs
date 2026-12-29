//! aurora's Dear ImGui, as much of it as the launcher draws with. Each `skies_imgui_*` function is
//! in `src/launcher/c/imgui_layer.cpp`: change one, change the other.
//!
//! What ImGui pushes and pops is a closure here (`ui.with_font(font, || ...)`), so nothing is left
//! pushed.

use std::ffi::c_void;
use std::marker::PhantomData;
use std::ptr::NonNull;

#[repr(C)]
#[derive(Clone, Copy, Debug, Default, PartialEq)]
pub struct Point {
    pub x: f32,
    pub y: f32,
}

pub const fn at(x: f32, y: f32) -> Point {
    Point { x, y }
}

/// A colour as ImGui packs it: red in the lowest byte, alpha in the highest.
#[repr(transparent)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Colour(u32);

pub const fn rgb(r: u8, g: u8, b: u8) -> Colour {
    rgba(r, g, b, 1.0)
}

pub const fn rgba(r: u8, g: u8, b: u8, alpha: f32) -> Colour {
    Colour(u32::from_le_bytes([r, g, b, (alpha.clamp(0.0, 1.0) * 255.0) as u8]))
}

fn to_byte(value: f32) -> u8 {
    (value.clamp(0.0, 1.0) * 255.0 + 0.5) as u8
}

impl Colour {
    /// Red, green, blue and alpha, each 0 to 1.
    pub fn parts(self) -> [f32; 4] {
        self.0.to_le_bytes().map(|byte| f32::from(byte) * (1.0 / 255.0))
    }

    pub fn from_parts(parts: [f32; 4]) -> Colour {
        Colour(u32::from_le_bytes(parts.map(to_byte)))
    }

    /// With its alpha made `alpha` of what it was.
    pub fn fade(self, alpha: f32) -> Colour {
        let [r, g, b, a] = self.parts();
        Colour::from_parts([r, g, b, a * alpha.clamp(0.0, 1.0)])
    }

    /// `amount` of the way to another colour; at 0 it is this one.
    pub fn mix(self, to: Colour, amount: f32) -> Colour {
        let (from, to) = (self.parts(), to.parts());
        Colour::from_parts(std::array::from_fn(|i| from[i] + (to[i] - from[i]) * amount))
    }
}

/// A string as the C side takes it.
#[repr(C)]
#[derive(Clone, Copy)]
struct Text<'a> {
    data: *const u8,
    size: usize,
    bytes: PhantomData<&'a [u8]>,
}

fn text<T: AsRef<[u8]> + ?Sized>(bytes: &T) -> Text<'_> {
    let bytes = bytes.as_ref();
    Text { data: bytes.as_ptr(), size: bytes.len(), bytes: PhantomData }
}

/// A typeface at one size. The atlas it is in lives as long as the ImGui context.
#[repr(transparent)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Font(NonNull<c_void>);

// SAFETY: it only names the font. Drawing with it needs a `Ui`, which stays on ImGui's thread.
unsafe impl Send for Font {}

impl Font {
    /// The `ImFont`, for the C++ that draws with it.
    pub fn as_ptr(self) -> *mut c_void {
        self.0.as_ptr()
    }
}

/// The style's colours the launcher sets (`ImGuiCol_*`).
#[repr(i32)]
#[derive(Clone, Copy, Debug)]
pub enum Part {
    Text = 0,
    TextDisabled = 1,
    WindowBg = 2,
    ChildBg = 3,
    PopupBg = 4,
    Border = 5,
    ScrollbarBg = 14,
    ScrollbarGrab = 15,
    ScrollbarGrabHovered = 16,
    ScrollbarGrabActive = 17,
    Button = 21,
    ButtonHovered = 22,
    ButtonActive = 23,
    /// The outline round what the keyboard or the controller is on.
    NavCursor = 54,
}

/// The keys a launcher script presses.
#[repr(i32)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Key {
    Up,
    Down,
    Left,
    Right,
    Enter,
    Escape,
}

const DRAW_CLOSED: i32 = 1;
const DRAW_ROUND_TOP: i32 = 0x30;

/// The style's sizes: roundings, paddings and so on, before they are scaled.
#[repr(C)]
pub struct Shape {
    pub window_rounding: f32,
    pub child_rounding: f32,
    /// Buttons', and the scrollbar's.
    pub frame_rounding: f32,
    pub scrollbar_size: f32,
    pub frame_padding: Point,
    pub item_spacing: Point,
    pub frame_border: f32,
}

#[repr(C)]
struct RawList {
    _opaque: [u8; 0],
}

#[repr(C)]
struct RawTouchEditor {
    _opaque: [u8; 0],
}

extern "C" {
    fn skies_imgui_add_font(data: *const c_void, size: usize, pixels: f32, density: f32) -> Option<Font>;
    fn skies_imgui_add_letters(data: *const c_void, size: usize, pixels: f32);
    fn skies_imgui_style_shape(shape: &Shape, scale: f32);
    fn skies_imgui_style_colour(which: Part, r: f32, g: f32, b: f32, a: f32);
    fn skies_imgui_style_nav_cursor(r: f32, g: f32, b: f32, a: f32);

    fn skies_imgui_display_size() -> Point;
    fn skies_imgui_delta_time() -> f32;
    fn skies_imgui_time() -> f64;
    fn skies_imgui_nav_visible() -> bool;
    fn skies_imgui_show_nav_cursor();
    fn skies_imgui_left_held() -> bool;
    fn skies_imgui_left_clicked() -> bool;
    fn skies_imgui_left_pressed() -> bool;
    fn skies_imgui_up_pressed() -> bool;
    fn skies_imgui_down_pressed() -> bool;
    fn skies_imgui_right_pressed() -> bool;
    fn skies_imgui_first_press() -> bool;
    fn skies_imgui_keep_focus();
    fn skies_imgui_escape_pressed() -> bool;
    fn skies_imgui_back_pressed() -> bool;
    fn skies_imgui_tap(p: Point);
    fn skies_imgui_press_key(which: Key);

    fn skies_imgui_begin_screen(name: Text);
    fn skies_imgui_end_screen();
    fn skies_imgui_begin_child(name: Text, size: Point, scrollbar: bool);
    fn skies_imgui_end_child();
    fn skies_imgui_begin_tooltip() -> bool;
    fn skies_imgui_end_tooltip();
    fn skies_imgui_set_tooltip(text: Text);

    fn skies_imgui_cursor() -> Point;
    fn skies_imgui_set_cursor(p: Point);
    fn skies_imgui_local_cursor() -> Point;
    fn skies_imgui_set_local_cursor(p: Point);
    fn skies_imgui_set_local_cursor_x(x: f32);
    fn skies_imgui_set_local_cursor_y(y: f32);
    fn skies_imgui_same_line(offset: f32, spacing: f32);
    fn skies_imgui_dummy(size: Point);
    fn skies_imgui_align_text_to_frame();
    fn skies_imgui_available() -> Point;
    fn skies_imgui_content_left() -> f32;
    fn skies_imgui_frame_padding() -> Point;
    fn skies_imgui_item_spacing() -> Point;

    fn skies_imgui_push_id(id: Text);
    fn skies_imgui_push_id_number(id: i32);
    fn skies_imgui_pop_id();
    fn skies_imgui_push_font(font: Font);
    fn skies_imgui_pop_font();
    fn skies_imgui_push_colour(which: Part, colour: Colour);
    fn skies_imgui_pop_colours(count: i32);
    fn skies_imgui_push_alpha(alpha: f32);
    fn skies_imgui_pop_alpha();
    fn skies_imgui_alpha() -> f32;
    fn skies_imgui_begin_disabled(disabled: bool);
    fn skies_imgui_end_disabled();
    fn skies_imgui_push_wrap(x: f32);
    fn skies_imgui_pop_wrap();

    fn skies_imgui_text(text: Text);
    fn skies_imgui_text_size(text: Text) -> Point;
    fn skies_imgui_line_height() -> f32;
    fn skies_imgui_font_height(font: Font) -> f32;
    fn skies_imgui_font_text_size(font: Font, text: Text) -> Point;

    fn skies_imgui_button(label: Text, size: Point) -> bool;
    fn skies_imgui_small_button(label: Text) -> bool;
    fn skies_imgui_arrow_button(id: Text, down: bool) -> bool;
    fn skies_imgui_invisible_button(id: Text, size: Point) -> bool;
    fn skies_imgui_item_id() -> u32;
    fn skies_imgui_item_hovered() -> bool;
    fn skies_imgui_item_focused() -> bool;
    fn skies_imgui_item_active() -> bool;
    fn skies_imgui_reach_item(middle: &mut Point) -> bool;
    fn skies_imgui_item_right() -> f32;
    fn skies_imgui_disabled() -> bool;
    fn skies_imgui_item_default_focus();
    fn skies_imgui_focus_last_item();
    fn skies_imgui_focus_next_item();
    fn skies_imgui_take_focus();
    fn skies_imgui_nav_item() -> u32;
    fn skies_imgui_window_focused() -> bool;
    fn skies_imgui_window_top() -> f32;
    fn skies_imgui_window_height() -> f32;
    fn skies_imgui_scroll() -> f32;
    fn skies_imgui_scroll_end() -> f32;
    fn skies_imgui_scroll_to(y: f32);
    fn skies_imgui_kept(id: u32, initial: f32) -> f32;
    fn skies_imgui_keep(id: u32, value: f32);

    fn skies_imgui_window_list() -> NonNull<RawList>;
    fn skies_imgui_background_list() -> NonNull<RawList>;
    fn skies_imgui_foreground_list() -> NonNull<RawList>;
    fn skies_imgui_draw_line(list: NonNull<RawList>, a: Point, b: Point, colour: Colour, width: f32);
    fn skies_imgui_draw_rect(list: NonNull<RawList>, a: Point, b: Point, colour: Colour, rounding: f32, width: f32);
    fn skies_imgui_fill_rect(list: NonNull<RawList>, a: Point, b: Point, colour: Colour, rounding: f32, flags: i32);
    fn skies_imgui_fill_rect_fade(list: NonNull<RawList>, a: Point, b: Point, top: Colour, bottom: Colour);
    fn skies_imgui_draw_circle(list: NonNull<RawList>, c: Point, r: f32, colour: Colour, segments: i32, width: f32);
    fn skies_imgui_fill_circle(list: NonNull<RawList>, c: Point, r: f32, colour: Colour, segments: i32);
    fn skies_imgui_draw_polyline(
        list: NonNull<RawList>,
        points: *const Point,
        count: usize,
        colour: Colour,
        flags: i32,
        width: f32,
    );
    fn skies_imgui_fill_convex(list: NonNull<RawList>, points: *const Point, count: usize, colour: Colour);
    fn skies_imgui_fill_concave(list: NonNull<RawList>, points: *const Point, count: usize, colour: Colour);
    fn skies_imgui_draw_text(list: NonNull<RawList>, at: Point, colour: Colour, text: Text);
    fn skies_imgui_draw_font_text(list: NonNull<RawList>, font: Font, at: Point, colour: Colour, text: Text);
    fn skies_imgui_draw_image(list: NonNull<RawList>, texture: u64, a: Point, b: Point, colour: Colour);
    fn skies_imgui_push_clip(list: NonNull<RawList>, a: Point, b: Point);
    fn skies_imgui_push_wider_clip(list: NonNull<RawList>, a: Point, b: Point);
    fn skies_imgui_pop_clip(list: NonNull<RawList>);

    fn skies_touch_editor_open(path: Text, style_name: Text) -> NonNull<RawTouchEditor>;
    fn skies_touch_editor_close(editor: NonNull<RawTouchEditor>);
    fn skies_touch_editor_select(editor: NonNull<RawTouchEditor>, control: i32);
    fn skies_touch_editor_draw(
        editor: NonNull<RawTouchEditor>,
        size: f32,
        letters: Font,
        text: Font,
        ui_scale: f32,
    ) -> bool;
    fn skies_touch_editor_changed(editor: NonNull<RawTouchEditor>) -> bool;
    fn skies_touch_editor_save(editor: NonNull<RawTouchEditor>, path: Text) -> bool;
}

/// ImGui while a frame is being built. Whoever makes one vouches for that, so every call through
/// it is safe.
pub struct Ui {
    _this_thread_only: PhantomData<*mut ()>,
}

impl Ui {
    /// # Safety
    /// This thread has ImGui's current context and is between `NewFrame` and `Render` for as long
    /// as this lives.
    pub unsafe fn in_frame() -> Ui {
        Ui { _this_thread_only: PhantomData }
    }
}

/// Adds a typeface to the atlas, `pixels` high and drawn at 1/`density` of that.
///
/// # Safety
/// This thread has ImGui's current context, and its atlas is not built yet.
pub unsafe fn add_font(ttf: &'static [u8], pixels: f32, density: f32) -> Option<Font> {
    skies_imgui_add_font(ttf.as_ptr().cast(), ttf.len(), pixels, density)
}

/// Adds another typeface's letters to the one just added, for what that one lacks.
///
/// # Safety
/// As `add_font`, straight after it.
pub unsafe fn add_letters(ttf: &'static [u8], pixels: f32) {
    skies_imgui_add_letters(ttf.as_ptr().cast(), ttf.len(), pixels);
}

/// Sets the style's sizes, made `scale` times as big, and its colours.
///
/// # Safety
/// This thread has ImGui's current context.
pub unsafe fn set_style(shape: &Shape, scale: f32, colours: &[(Part, [f32; 4])], nav_cursor: [f32; 4]) {
    skies_imgui_style_shape(shape, scale);
    for (part, [r, g, b, a]) in colours {
        skies_imgui_style_colour(*part, *r, *g, *b, *a);
    }
    let [r, g, b, a] = nav_cursor;
    skies_imgui_style_nav_cursor(r, g, b, a);
}

/// A touch at the point and off it again, for the next frames.
///
/// # Safety
/// This thread has ImGui's current context, and no frame is open.
pub unsafe fn tap(p: Point) {
    skies_imgui_tap(p)
}

/// A key pressed and let go, for the next frames.
///
/// # Safety
/// As `tap`.
pub unsafe fn press_key(which: Key) {
    skies_imgui_press_key(which)
}

/// Methods that only call the C function named, which `Ui`'s existence makes safe.
macro_rules! calls {
    ($($(#[$doc:meta])* $name:ident($($arg:ident: $type:ty),*) $(-> $result:ty)? = $c:ident;)*) => {
        $($(#[$doc])* pub fn $name(&self $(, $arg: $type)*) $(-> $result)? {
            // SAFETY: a `Ui` is only there while ImGui's frame is open on this thread.
            unsafe { $c($($arg),*) }
        })*
    };
}

impl Ui {
    calls! {
        display_size() -> Point = skies_imgui_display_size;
        /// Seconds since the last frame.
        delta_time() -> f32 = skies_imgui_delta_time;
        time() -> f64 = skies_imgui_time;
        /// Whether the keyboard's or the controller's place is shown.
        nav_visible() -> bool = skies_imgui_nav_visible;
        show_nav_cursor() = skies_imgui_show_nav_cursor;
        /// The mouse's left button is down.
        left_held() -> bool = skies_imgui_left_held;
        left_clicked() -> bool = skies_imgui_left_clicked;
        /// The arrow or the D-pad.
        left_pressed() -> bool = skies_imgui_left_pressed;
        up_pressed() -> bool = skies_imgui_up_pressed;
        down_pressed() -> bool = skies_imgui_down_pressed;
        right_pressed() -> bool = skies_imgui_right_pressed;
        escape_pressed() -> bool = skies_imgui_escape_pressed;
        /// Escape, or the controller's button to the right (its A is the bottom one).
        back_pressed() -> bool = skies_imgui_back_pressed;

        /// Where the next item goes, on the screen.
        cursor() -> Point = skies_imgui_cursor;
        set_cursor(p: Point) = skies_imgui_set_cursor;
        /// Where the next item goes, in the window's own (scrolled) space.
        local_cursor() -> Point = skies_imgui_local_cursor;
        set_local_cursor(p: Point) = skies_imgui_set_local_cursor;
        set_local_cursor_x(x: f32) = skies_imgui_set_local_cursor_x;
        set_local_cursor_y(y: f32) = skies_imgui_set_local_cursor_y;
        /// Leaves room for something drawn by hand.
        dummy(size: Point) = skies_imgui_dummy;
        /// Lowers the next text to a button's line.
        align_text_to_frame() = skies_imgui_align_text_to_frame;
        available() -> Point = skies_imgui_available;
        content_left() -> f32 = skies_imgui_content_left;
        frame_padding() -> Point = skies_imgui_frame_padding;
        item_spacing() -> Point = skies_imgui_item_spacing;
        /// How solid everything is drawn (`with_alpha`).
        alpha() -> f32 = skies_imgui_alpha;
        /// The pushed font's height.
        line_height() -> f32 = skies_imgui_line_height;
        font_height(font: Font) -> f32 = skies_imgui_font_height;

        item_id() -> u32 = skies_imgui_item_id;
        item_hovered() -> bool = skies_imgui_item_hovered;
        item_focused() -> bool = skies_imgui_item_focused;
        item_active() -> bool = skies_imgui_item_active;
        /// The last item's right edge, on the screen.
        item_right() -> f32 = skies_imgui_item_right;
        /// Whether an item drawn now is greyed.
        disabled() -> bool = skies_imgui_disabled;
        /// Makes the last item the window's first choice of focus.
        item_default_focus() = skies_imgui_item_default_focus;
        focus_last_item() = skies_imgui_focus_last_item;
        focus_next_item() = skies_imgui_focus_next_item;
        /// Gives the last item the focus at once, shown and scrolled to.
        take_focus() = skies_imgui_take_focus;
        /// What the keyboard or the controller is on.
        nav_item() -> u32 = skies_imgui_nav_item;
        /// The window's (or child's) top edge, on the screen.
        window_top() -> f32 = skies_imgui_window_top;
        window_height() -> f32 = skies_imgui_window_height;
        /// How far down the window (or child) is scrolled, and the furthest it goes.
        scroll() -> f32 = skies_imgui_scroll;
        scroll_end() -> f32 = skies_imgui_scroll_end;
        scroll_to(y: f32) = skies_imgui_scroll_to;
        /// Whether Up or Down has just gone down: not one held until it repeats.
        first_press() -> bool = skies_imgui_first_press;
        /// Up or Down, if ImGui is about to move the focus by it, moves it nowhere this frame.
        keep_focus() = skies_imgui_keep_focus;
        /// Whether what the keyboard or the controller is on is in this window (or child).
        window_focused() -> bool = skies_imgui_window_focused;
        /// A number the window keeps between frames for an item.
        kept(id: u32, initial: f32) -> f32 = skies_imgui_kept;
        keep(id: u32, value: f32) = skies_imgui_keep;
    }

    /// The last item's middle, on the screen, when its window shows it there. When not, the window
    /// scrolls to it.
    pub fn reach_item(&self) -> Option<Point> {
        let mut middle = at(0.0, 0.0);
        // SAFETY: as in `calls!`.
        unsafe { skies_imgui_reach_item(&mut middle) }.then_some(middle)
    }

    pub fn focus_next_item_if(&self, wanted: bool) {
        if wanted {
            self.focus_next_item();
        }
    }

    /// Puts the next item on the last one's line, `spacing` after it.
    pub fn beside(&self, spacing: f32) {
        // SAFETY: as in `calls!`.
        unsafe { skies_imgui_same_line(0.0, spacing) }
    }

    /// Puts the next item on the last one's line, `x` from the window's left.
    pub fn same_line_at(&self, x: f32) {
        // SAFETY: as in `calls!`.
        unsafe { skies_imgui_same_line(x, -1.0) }
    }

    /// Everything between a push and its pop.
    fn between<R>(&self, push: impl FnOnce(), pop: unsafe extern "C" fn(), inside: impl FnOnce() -> R) -> R {
        push();
        let result = inside();
        // SAFETY: as in `calls!`; it pops what `push` pushed, `inside` having popped its own.
        unsafe { pop() };
        result
    }

    /// A window over the whole screen, with nothing of its own to see.
    pub fn screen<R>(&self, name: &str, inside: impl FnOnce() -> R) -> R {
        // SAFETY: as in `calls!`, and so for each below.
        self.between(|| unsafe { skies_imgui_begin_screen(text(name)) }, skies_imgui_end_screen, inside)
    }

    pub fn child<R>(&self, name: &str, size: Point, scrollbar: bool, inside: impl FnOnce() -> R) -> R {
        self.between(|| unsafe { skies_imgui_begin_child(text(name), size, scrollbar) }, skies_imgui_end_child, inside)
    }

    pub fn tooltip(&self, inside: impl FnOnce()) {
        if unsafe { skies_imgui_begin_tooltip() } {
            inside();
            unsafe { skies_imgui_end_tooltip() };
        }
    }

    pub fn set_tooltip(&self, words: impl AsRef<[u8]>) {
        unsafe { skies_imgui_set_tooltip(text(&words)) }
    }

    pub fn with_id<R>(&self, id: &str, inside: impl FnOnce() -> R) -> R {
        self.between(|| unsafe { skies_imgui_push_id(text(id)) }, skies_imgui_pop_id, inside)
    }

    pub fn with_index<R>(&self, index: usize, inside: impl FnOnce() -> R) -> R {
        self.between(|| unsafe { skies_imgui_push_id_number(index as i32) }, skies_imgui_pop_id, inside)
    }

    pub fn with_font<R>(&self, font: Font, inside: impl FnOnce() -> R) -> R {
        self.between(|| unsafe { skies_imgui_push_font(font) }, skies_imgui_pop_font, inside)
    }

    pub fn with_colours<R>(&self, colours: &[(Part, Colour)], inside: impl FnOnce() -> R) -> R {
        for (part, colour) in colours {
            unsafe { skies_imgui_push_colour(*part, *colour) };
        }
        let result = inside();
        unsafe { skies_imgui_pop_colours(colours.len() as i32) };
        result
    }

    pub fn with_alpha<R>(&self, alpha: f32, inside: impl FnOnce() -> R) -> R {
        self.between(|| unsafe { skies_imgui_push_alpha(alpha) }, skies_imgui_pop_alpha, inside)
    }

    /// Greyed and dead to the player when `disabled`; within one that is, it stays so.
    pub fn disabled_if<R>(&self, disabled: bool, inside: impl FnOnce() -> R) -> R {
        self.between(|| unsafe { skies_imgui_begin_disabled(disabled) }, skies_imgui_end_disabled, inside)
    }

    /// Text wraps `width` from where the next item goes.
    pub fn wrapped<R>(&self, width: f32, inside: impl FnOnce() -> R) -> R {
        let right = self.local_cursor().x + width;
        self.between(|| unsafe { skies_imgui_push_wrap(right) }, skies_imgui_pop_wrap, inside)
    }

    pub fn text(&self, words: impl AsRef<[u8]>) {
        unsafe { skies_imgui_text(text(&words)) }
    }

    pub fn text_size(&self, words: impl AsRef<[u8]>) -> Point {
        unsafe { skies_imgui_text_size(text(&words)) }
    }

    /// A line's size in `font`, whichever is pushed.
    pub fn font_text_size(&self, font: Font, words: impl AsRef<[u8]>) -> Point {
        unsafe { skies_imgui_font_text_size(font, text(&words)) }
    }

    /// A width of 0 fits the label.
    pub fn button(&self, label: impl AsRef<[u8]>, size: Point) -> bool {
        unsafe { skies_imgui_button(text(&label), size) }
    }

    pub fn small_button(&self, label: &str) -> bool {
        unsafe { skies_imgui_small_button(text(label)) }
    }

    pub fn up_button(&self, id: &str) -> bool {
        unsafe { skies_imgui_arrow_button(text(id), false) }
    }

    pub fn down_button(&self, id: &str) -> bool {
        unsafe { skies_imgui_arrow_button(text(id), true) }
    }

    /// A button to draw over by hand.
    pub fn invisible_button(&self, id: &str, size: Point) -> bool {
        unsafe { skies_imgui_invisible_button(text(id), size) }
    }

    /// What the window draws.
    pub fn window_list(&self) -> DrawList<'_> {
        DrawList { raw: unsafe { skies_imgui_window_list() }, frame: PhantomData }
    }

    /// What is drawn behind every window.
    pub fn background_list(&self) -> DrawList<'_> {
        DrawList { raw: unsafe { skies_imgui_background_list() }, frame: PhantomData }
    }

    /// What is drawn over every window.
    pub fn foreground_list(&self) -> DrawList<'_> {
        DrawList { raw: unsafe { skies_imgui_foreground_list() }, frame: PhantomData }
    }
}

/// Shapes and words, in the order they are drawn.
#[derive(Clone, Copy)]
pub struct DrawList<'a> {
    raw: NonNull<RawList>,
    frame: PhantomData<&'a Ui>,
}

// SAFETY of the calls below: the list is ImGui's own and lives as long as the frame `'a` borrows;
// a slice's points are read only during the call.
impl DrawList<'_> {
    pub fn line(self, a: Point, b: Point, colour: Colour, width: f32) {
        unsafe { skies_imgui_draw_line(self.raw, a, b, colour, width) }
    }

    /// A rectangle's outline.
    pub fn rect(self, a: Point, b: Point, colour: Colour, rounding: f32, width: f32) {
        unsafe { skies_imgui_draw_rect(self.raw, a, b, colour, rounding, width) }
    }

    pub fn fill_rect(self, a: Point, b: Point, colour: Colour, rounding: f32) {
        unsafe { skies_imgui_fill_rect(self.raw, a, b, colour, rounding, 0) }
    }

    /// Rounded at its top corners only.
    pub fn fill_rect_round_top(self, a: Point, b: Point, colour: Colour, rounding: f32) {
        unsafe { skies_imgui_fill_rect(self.raw, a, b, colour, rounding, DRAW_ROUND_TOP) }
    }

    /// From `top` to `bottom`.
    pub fn fill_rect_fade(self, a: Point, b: Point, top: Colour, bottom: Colour) {
        unsafe { skies_imgui_fill_rect_fade(self.raw, a, b, top, bottom) }
    }

    /// A circle's outline.
    pub fn circle(self, c: Point, r: f32, colour: Colour, segments: i32, width: f32) {
        unsafe { skies_imgui_draw_circle(self.raw, c, r, colour, segments, width) }
    }

    pub fn fill_circle(self, c: Point, r: f32, colour: Colour, segments: i32) {
        unsafe { skies_imgui_fill_circle(self.raw, c, r, colour, segments) }
    }

    pub fn open_line(self, points: &[Point], colour: Colour, width: f32) {
        unsafe { skies_imgui_draw_polyline(self.raw, points.as_ptr(), points.len(), colour, 0, width) }
    }

    /// A line through the points and back to the first.
    pub fn closed_line(self, points: &[Point], colour: Colour, width: f32) {
        unsafe { skies_imgui_draw_polyline(self.raw, points.as_ptr(), points.len(), colour, DRAW_CLOSED, width) }
    }

    pub fn fill_convex(self, points: &[Point], colour: Colour) {
        unsafe { skies_imgui_fill_convex(self.raw, points.as_ptr(), points.len(), colour) }
    }

    pub fn fill_concave(self, points: &[Point], colour: Colour) {
        unsafe { skies_imgui_fill_concave(self.raw, points.as_ptr(), points.len(), colour) }
    }

    /// In the font pushed.
    pub fn text(self, at: Point, colour: Colour, words: impl AsRef<[u8]>) {
        unsafe { skies_imgui_draw_text(self.raw, at, colour, text(&words)) }
    }

    pub fn font_text(self, font: Font, at: Point, colour: Colour, words: impl AsRef<[u8]>) {
        unsafe { skies_imgui_draw_font_text(self.raw, font, at, colour, text(&words)) }
    }

    /// `texture` is an `ImTextureID` the renderer knows.
    pub fn image(self, texture: u64, a: Point, b: Point, tint: Colour) {
        unsafe { skies_imgui_draw_image(self.raw, texture, a, b, tint) }
    }

    /// What `inside` draws, cut to the rectangle.
    pub fn clipped(self, a: Point, b: Point, inside: impl FnOnce()) {
        unsafe { skies_imgui_push_clip(self.raw, a, b) };
        inside();
        unsafe { skies_imgui_pop_clip(self.raw) };
    }

    /// What `inside` draws, cut to the rectangle alone: it may reach out of its window.
    pub fn reaching(self, a: Point, b: Point, inside: impl FnOnce()) {
        unsafe { skies_imgui_push_wider_clip(self.raw, a, b) };
        inside();
        unsafe { skies_imgui_pop_clip(self.raw) };
    }
}

/// Arranging the touch controls: the editor the game shares (src/features/controls/touch_layout.h).
#[derive(Debug)]
pub struct TouchEditor {
    raw: NonNull<RawTouchEditor>,
}

// SAFETY of the calls below: `raw` came from `skies_touch_editor_open` and is freed only by `drop`.
impl TouchEditor {
    /// Opens on the style's arrangement: what the file at `path` keeps of it, or its own.
    pub fn open(path: &[u8], style: &[u8]) -> TouchEditor {
        TouchEditor { raw: unsafe { skies_touch_editor_open(text(path), text(style)) } }
    }

    /// Chooses a control, by its number.
    pub fn select(&mut self, control: i32) {
        unsafe { skies_touch_editor_select(self.raw, control) }
    }

    /// Draws it over the whole window, the controls at `size` (1 is medium). True once Done is
    /// pressed.
    pub fn draw(&mut self, _: &Ui, size: f32, letters: Font, words: Font, ui_scale: f32) -> bool {
        unsafe { skies_touch_editor_draw(self.raw, size, letters, words, ui_scale) }
    }

    pub fn changed(&self) -> bool {
        unsafe { skies_touch_editor_changed(self.raw) }
    }

    /// Writes the arrangement to the file; false when it couldn't.
    pub fn save(&self, path: &[u8]) -> bool {
        unsafe { skies_touch_editor_save(self.raw, text(path)) }
    }
}

impl Drop for TouchEditor {
    fn drop(&mut self) {
        unsafe { skies_touch_editor_close(self.raw) }
    }
}
