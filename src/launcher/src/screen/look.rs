//! How the launcher looks: its colours, its typefaces, its size, and the pieces every deck is
//! made of.

use super::Aim;
use crate::imgui::{self, at, rgb, rgba, Colour, DrawList, Font, Part, Point, Shape, Ui};
use crate::options::{Choice, Deck};
use crate::rules::Launcher;

pub struct DeckLook {
    pub name: &'static str,
    pub intro: &'static str,
    pub moon: Colour,
}

/// Each deck's, in `Deck`'s order.
pub const DECK_LOOKS: [DeckLook; 9] = [
    DeckLook {
        name: "Disc & Setup",
        intro: "Everything the voyage can't start without.",
        moon: rgb(222, 226, 236),
    },
    DeckLook {
        name: "Graphics",
        intro: "How the skies look. With all of these off, the game draws as the GameCube did.",
        moon: rgb(86, 170, 255),
    },
    DeckLook { name: "Gameplay", intro: "How the voyage plays.", moon: rgb(255, 98, 88) },
    DeckLook { name: "Sound", intro: "What you hear on deck.", moon: rgb(92, 214, 132) },
    DeckLook {
        name: "Prototypes",
        intro: "Features still being built. Here be sky whales: expect the odd bump, and tell the crew. \
                The ones marked demanding need a strong, modern graphics card.",
        moon: rgb(190, 136, 255),
    },
    DeckLook {
        name: "Mods",
        intro: "Mods live in the scripts folder's mods folder. Tick the ones to load; lower in the list wins.",
        moon: rgb(255, 214, 72),
    },
    DeckLook {
        name: "Controls",
        intro: "Every key and controller button the game reads. Click one, then press the key or button you want.",
        moon: rgb(214, 168, 112),
    },
    DeckLook {
        name: "Cutscenes",
        intro: "An early version: five of the story's scenes to watch again. Hold Start to leave one; your saves are \
                left alone. Tell us on Discord what you think, and which scenes to add next.",
        moon: rgb(130, 214, 226),
    },
    DeckLook {
        name: "What's new",
        intro: "What changed in this version, and where to hear of the next one.",
        moon: rgb(255, 178, 112),
    },
];

pub const CREAM: Colour = rgb(255, 246, 224);
pub const DIM: Colour = rgb(176, 198, 230);
pub const GOLD: Colour = rgb(242, 193, 78);
pub const PANEL: Colour = rgba(13, 32, 64, 0.90);
pub const GOOD: Colour = rgb(126, 226, 150);
pub const BAD: Colour = rgb(255, 140, 120);
pub const AMBER: Colour = rgb(255, 196, 110);
const INK: Colour = rgb(16, 28, 52);
const BUTTON: Colour = rgb(40, 62, 100);
const BUTTON_HOVERED: Colour = rgb(58, 86, 132);
const CLEAR: Colour = rgba(255, 255, 255, 0.10);

/// How big the launcher draws. Every length in it is given at 1, the size it has in a 1280x720
/// window.
#[derive(Clone, Copy, Debug)]
pub struct Scale(f32);

impl Scale {
    /// A size that is not above 0 counts as 1.
    pub fn new(scale: f32) -> Scale {
        Scale(if scale > 0.0 { scale } else { 1.0 })
    }

    /// The size for a window of `width` by `height` (in ImGui's units) on a screen whose system
    /// asks for `content_scale` (SDL's display scale over its pixel density: 1 on a desktop
    /// monitor, 2.31 on the Odin 2's 7-inch 1080p screen). It grows to fill a big window and up to
    /// a third past that, where the layout goes compact to make room; never past what the system
    /// asks, and never below 1.
    pub fn for_window(width: f32, height: f32, content_scale: f32) -> Scale {
        let fit = (width / 1280.0).min(height / 720.0);
        Scale((fit * (4.0 / 3.0)).min(content_scale).max(1.0))
    }

    pub fn factor(self) -> f32 {
        self.0
    }

    pub fn px(self, length: f32) -> f32 {
        length * self.0
    }

    pub fn at(self, x: f32, y: f32) -> Point {
        at(self.px(x), self.px(y))
    }
}

/// The launcher's typefaces, as TTF bytes (assets/launcher).
#[derive(Clone, Copy)]
pub struct FontFiles {
    pub fredoka_medium: &'static [u8],
    pub fredoka_semibold: &'static [u8],
    /// Latin with its accents, Greek and Cyrillic, from U+0100 (assets/language).
    pub letters: &'static [u8],
    /// IM FELL English SC.
    pub fell: &'static [u8],
}

#[derive(Clone, Copy, Debug)]
pub struct Fonts {
    /// Fredoka Medium 17.
    pub body: Font,
    /// Fredoka Medium 14.
    pub small: Font,
    /// Fredoka SemiBold 19.
    pub bold: Font,
    /// IM Fell English SC 25.
    pub heading: Font,
    /// IM Fell English SC 34.
    pub title: Font,
}

/// Left and right of a button's words.
const BUTTON_PADDING: f32 = 14.0;

impl Fonts {
    /// Adds them to ImGui's atlas, rasterized at `density` pixels a point (the window's backing
    /// scale) and drawn at 1/`density` so they stay sharp on a Retina screen.
    ///
    /// # Safety
    /// This thread has ImGui's current context, and its atlas is not built yet.
    pub unsafe fn add(files: &FontFiles, scale: Scale, density: f32) -> Option<Fonts> {
        let add = |ttf, points| imgui::add_font(ttf, scale.px(points) * density, density);
        let body = add(files.fredoka_medium, 17.0)?;
        // The names of languages made by players (the Text language row), in letters Fredoka lacks.
        imgui::add_letters(files.letters, scale.px(18.5) * density);
        Some(Fonts {
            body,
            small: add(files.fredoka_medium, 14.0)?,
            bold: add(files.fredoka_semibold, 19.0)?,
            heading: add(files.fell, 25.0)?,
            title: add(files.fell, 34.0)?,
        })
    }
}

/// Sets the style the launcher draws with: rounded, gold on deep blue.
///
/// # Safety
/// This thread has ImGui's current context.
pub unsafe fn apply_style(scale: Scale, handheld: bool) {
    let shape = Shape {
        window_rounding: 14.0,
        child_rounding: 10.0,
        frame_rounding: 10.0,
        // On a handheld a finger holds it (the touch area is wider still).
        scrollbar_size: if handheld { 18.0 } else { 12.0 },
        frame_padding: at(BUTTON_PADDING, 6.0),
        item_spacing: at(10.0, 6.0),
        frame_border: 1.0,
    };
    let colours = [
        (Part::Text, CREAM.parts()),
        (Part::TextDisabled, [0.6, 0.66, 0.76, 1.0]),
        (Part::Border, [1.0, 1.0, 1.0, 0.10]),
        (Part::Button, [0.16, 0.24, 0.39, 1.0]),
        (Part::ButtonHovered, [0.23, 0.34, 0.52, 1.0]),
        (Part::ButtonActive, GOLD.parts()),
        (Part::ScrollbarBg, [0.0; 4]),
        (Part::ScrollbarGrab, [1.0, 1.0, 1.0, 0.18]),
        (Part::ScrollbarGrabHovered, [1.0, 1.0, 1.0, 0.28]),
        (Part::ScrollbarGrabActive, GOLD.parts()),
        (Part::ChildBg, [0.0; 4]),
        (Part::WindowBg, [0.0; 4]),
        (Part::PopupBg, PANEL.parts()),
    ];
    imgui::set_style(&shape, scale.factor(), &colours, [1.0, 1.0, 1.0, 0.85]);
}

/// What a deck draws with, and the options it draws.
#[derive(Clone, Copy)]
pub struct Look<'a> {
    pub ui: &'a Ui,
    pub launcher: &'a Launcher,
    pub fonts: Fonts,
    pub u: Scale,
    /// What a launcher script looks for.
    pub aim: Option<&'a Aim>,
}

impl<'a> Look<'a> {
    /// Names the item just drawn for a launcher script (docs/launcher.md, "A script"): "deck graphics".
    pub fn mark(&self, kind: &str, name: &str) {
        if let Some(aim) = self.aim {
            aim.pass(self.ui, kind, name);
        }
    }

    pub fn list(&self) -> DrawList<'a> {
        self.ui.window_list()
    }

    /// Room for something `height` tall.
    pub fn gap(&self, height: f32) {
        self.ui.dummy(self.u.at(0.0, height));
    }

    pub fn beside(&self, spacing: f32) {
        self.ui.beside(self.u.px(spacing));
    }

    /// Text in the font pushed.
    pub fn text(&self, colour: Colour, words: impl AsRef<[u8]>) {
        self.ui.with_colours(&[(Part::Text, colour)], || self.ui.text(words));
    }

    pub fn font_text(&self, font: Font, colour: Colour, words: impl AsRef<[u8]>) {
        self.ui.with_font(font, || self.text(colour, words));
    }

    /// Text that wraps at `width`.
    pub fn paragraph(&self, font: Font, colour: Colour, width: f32, words: impl AsRef<[u8]>) {
        self.ui.with_font(font, || self.ui.wrapped(width, || self.text(colour, words)));
    }

    pub fn heading(&self, words: &str) {
        self.font_text(self.fonts.heading, CREAM, words);
    }

    /// A thin line across, and what follows it `below` lower.
    pub fn rule(&self, width: f32, below: f32) {
        let p = self.ui.cursor();
        self.list().line(p, at(p.x + width, p.y), CLEAR, self.u.px(1.0));
        self.gap(below);
    }

    /// A small rounded word beside an option's name.
    pub fn tag(&self, words: &str, colour: Colour) {
        let (ui, u) = (self.ui, self.u);
        ui.with_font(self.fonts.small, || {
            let size = ui.text_size(words);
            let mut p = ui.cursor();
            p.y += u.px(3.0);
            let end = at(p.x + size.x + u.px(14.0), p.y + size.y + u.px(4.0));
            let list = self.list();
            list.fill_rect(p, end, colour.fade(0.22), u.px(9.0));
            list.rect(p, end, colour.fade(0.7), u.px(9.0), 1.0);
            list.text(at(p.x + u.px(7.0), p.y + u.px(2.0)), colour, words);
            ui.dummy(at(size.x + u.px(14.0), size.y + u.px(6.0)));
        });
    }

    /// A switch, sliding to `on`. True when it is pressed.
    pub fn switch(&self, id: &str, on: bool) -> bool {
        let (ui, u) = (self.ui, self.u);
        let p = ui.cursor();
        let (w, h) = (u.px(54.0), u.px(28.0));
        let pressed = ui.invisible_button(id, at(w, h));
        let target = if on != pressed { 1.0 } else { 0.0 };
        let item = ui.item_id();
        let mut shown = ui.kept(item, target);
        shown += (target - shown) * (ui.delta_time() * 14.0).min(1.0);
        ui.keep(item, shown);

        let (off, lit) = (SWITCH_OFF.parts(), GOLD.parts());
        let mut colour: [f32; 4] = std::array::from_fn(|i| off[i] + (lit[i] - off[i]) * shown);
        colour[3] = if ui.disabled() { 0.4 } else { 1.0 };
        let list = self.list();
        let end = at(p.x + w, p.y + h);
        list.fill_rect(p, end, Colour::from_parts(colour), h * 0.5);
        if ui.item_hovered() {
            list.rect(p, end, rgba(255, 255, 255, 0.5), h * 0.5, u.px(1.5));
        }
        let knob = p.x + h * 0.5 + shown * (w - h);
        let r = h * 0.5 - u.px(3.0);
        list.fill_circle(at(knob, p.y + h * 0.5 + u.px(1.0)), r, rgba(0, 0, 0, 0.25), 24);
        list.fill_circle(at(knob, p.y + h * 0.5), r, rgb(255, 252, 244), 24);
        pressed
    }

    /// A deck's plain button, which takes the deck's colour while it is held (`None`: gold, the
    /// style's).
    pub fn button(&self, label: &str, held: Option<Colour>) -> bool {
        let colours = [
            (Part::Button, BUTTON),
            (Part::ButtonHovered, BUTTON_HOVERED),
            (Part::ButtonActive, held.unwrap_or(GOLD)),
        ];
        let size = self.u.at(0.0, 30.0);
        self.ui.with_colours(&colours, || self.ui.button(label, size))
    }

    /// One of a row of buttons, lit when it is the one chosen.
    pub fn choice_button(&self, label: &str, lit: bool, moon: Colour) -> bool {
        let colours = [
            (Part::Button, if lit { moon.fade(0.85) } else { BUTTON }),
            (Part::ButtonHovered, if lit { moon } else { BUTTON_HOVERED }),
            (Part::ButtonActive, moon),
            (Part::Text, if lit { INK } else { CREAM }),
        ];
        let size = self.u.at(0.0, 30.0);
        self.ui.with_colours(&colours, || self.ui.button(label, size)) && !lit
    }

    /// Buttons in a row, or more rows where one is not enough, the one that is `value` lit; a choice that can't be made (its `met` is
    /// false) is greyed. The choice just made, if any.
    pub fn choices(&self, id: &str, list: &[Choice], met: &[bool], value: &[u8], moon: Colour) -> Option<&'static str> {
        let mut value = value;
        let mut chosen = None;
        let (room, mut used) = (self.ui.available().x, 0.0);
        self.ui.with_id("##choices", || {
            for (i, (choice, met)) in list.iter().zip(met).enumerate() {
                let button = self.ui.text_size(choice.label).x + self.u.px(2.0 * BUTTON_PADDING);
                used += button;
                // There can be any number of language mods: one that doesn't fit starts another row.
                if i > 0 && used + self.u.px(6.0) <= room {
                    self.beside(6.0);
                    used += self.u.px(6.0);
                } else {
                    used = button;
                }
                let lit = value == choice.value.as_bytes();
                let pressed = self.ui.disabled_if(!met, || {
                    let pressed = self.choice_button(choice.label, lit, moon);
                    self.mark("set", &format!("{id} {}", choice.value));
                    pressed
                });
                if pressed {
                    value = choice.value.as_bytes();
                    chosen = Some(choice.value);
                }
            }
        });
        chosen
    }

    /// A key's or a button's cell: its name on a button, or `ask` pulsing while it `listens`.
    pub fn binding_cell(&self, id: &str, name: &str, ask: Option<&str>, width: f32, time: f64, moon: Colour) -> bool {
        let pulse = 0.55 + 0.45 * (time * 6.0).sin() as f32;
        let listening = ask.is_some();
        let colours = [
            (Part::Button, if listening { moon.fade(0.35 + 0.4 * pulse) } else { BUTTON }),
            (Part::ButtonHovered, if listening { moon.fade(0.8) } else { BUTTON_HOVERED }),
            (Part::ButtonActive, moon),
            (Part::Text, if !listening && name.is_empty() { DIM } else { CREAM }),
        ];
        let words = ask.unwrap_or(if name.is_empty() { "none" } else { name });
        self.ui.with_id(id, || {
            let size = at(width, self.u.px(30.0));
            self.ui.with_colours(&colours, || self.ui.button(format!("{words}##cell"), size))
        })
    }

    /// A button in colours of its own: plain, hovered, held, its border and its words.
    pub fn painted_button(&self, label: &str, height: f32, colours: &[(Part, Colour)]) -> bool {
        self.ui.with_font(self.fonts.body, || {
            self.ui.with_colours(colours, || self.ui.button(label, self.u.at(0.0, height)))
        })
    }

    /// The bar's buttons, dark glass with a gold edge.
    pub fn small_button(&self, label: &str) -> bool {
        let colours = [
            (Part::Button, rgba(13, 32, 64, 0.75)),
            (Part::ButtonHovered, rgba(40, 70, 120, 0.9)),
            (Part::ButtonActive, GOLD),
            (Part::Border, GOLD.fade(0.6)),
        ];
        self.painted_button(label, 40.0, &colours)
    }

    /// In Discord's blurple, so it reads as a link out of the launcher rather than one of its own
    /// controls.
    pub fn discord_button(&self, label: &str, height: f32) -> bool {
        let colours = [
            (Part::Button, rgba(88, 101, 242, 0.85)),
            (Part::ButtonHovered, rgba(118, 130, 255, 0.95)),
            (Part::ButtonActive, rgb(64, 78, 220)),
            (Part::Border, rgba(214, 220, 255, 0.7)),
            (Part::Text, rgb(255, 255, 255)),
        ];
        self.painted_button(label, height, &colours)
    }

    /// Words by the mouse while it is over the last item.
    pub fn small_tooltip(&self, words: &str) {
        if self.ui.item_hovered() {
            self.ui.tooltip(|| self.ui.with_font(self.fonts.small, || self.ui.text(words)));
        }
    }

    /// The end of a path, with "..." before it, when the whole is wider than `width`.
    pub fn shorten(&self, path: &[u8], width: f32) -> Vec<u8> {
        let fits = |words: &[u8]| self.ui.text_size(words).x <= width;
        if fits(path) {
            return path.into();
        }
        let mut tail = path;
        loop {
            let short = [b"...", tail].concat();
            if tail.len() <= 4 || fits(&short) {
                return short;
            }
            tail = &tail[1..];
        }
    }
}

/// A switch that is off.
const SWITCH_OFF: Colour = rgb(58, 80, 116);

pub fn moon(deck: Deck) -> Colour {
    DECK_LOOKS[deck as usize].moon
}
