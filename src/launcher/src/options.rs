//! The options the launcher offers, each tied to the command-line flags it stands for. Adding a
//! flag to the launcher is a row here and its line in docs/launcher.md.

/// The launcher's sections: six under a Moon's colour, then Controls under a ship's wheel, and
/// Cutscenes and What's new under a compass star.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Deck {
    Setup,
    Graphics,
    Gameplay,
    Sound,
    Prototypes,
    Mods,
    Controls,
    Cutscenes,
    News,
}

impl Deck {
    /// Every deck, in order.
    pub const ALL: [Deck; 9] = [
        Deck::Setup,
        Deck::Graphics,
        Deck::Gameplay,
        Deck::Sound,
        Deck::Prototypes,
        Deck::Mods,
        Deck::Controls,
        Deck::Cutscenes,
        Deck::News,
    ];

    /// Its name in a launcher script.
    pub fn id(self) -> &'static str {
        match self {
            Deck::Setup => "setup",
            Deck::Graphics => "graphics",
            Deck::Gameplay => "gameplay",
            Deck::Sound => "sound",
            Deck::Prototypes => "prototypes",
            Deck::Mods => "mods",
            Deck::Controls => "controls",
            Deck::Cutscenes => "cutscenes",
            Deck::News => "news",
        }
    }

    /// Android can't start itself again, so a scene would close the app rather than come back to the
    /// list: no Cutscenes there.
    pub fn shown(self, android: bool) -> bool {
        self != Deck::Cutscenes || !android
    }

    /// The decks that open over the game while it is played: not what it starts with (the discs, the
    /// mods, a cutscene).
    pub fn in_game(self) -> bool {
        matches!(self, Deck::Graphics | Deck::Gameplay | Deck::Sound | Deck::Prototypes | Deck::Controls)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    /// "on" or "off".
    Toggle,
    /// One of `choices`.
    Choice,
    /// A path, empty when unset.
    File,
    /// A path, empty when unset.
    Folder,
}

/// The system the launcher runs on, which decides some of the options.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Platform {
    Mac,
    Windows,
    Linux,
    Android,
}

impl Platform {
    /// The one this was built for.
    pub const HERE: Platform = if cfg!(target_os = "android") {
        Platform::Android
    } else if cfg!(target_os = "macos") {
        Platform::Mac
    } else if cfg!(windows) {
        Platform::Windows
    } else {
        Platform::Linux
    };
}

#[derive(Clone, Copy, Debug)]
pub struct Choice {
    /// What the settings file keeps.
    pub value: &'static str,
    /// What the button says.
    pub label: &'static str,
    /// The flags it stands for, space-separated (none for the default).
    pub args: &'static str,
    /// An option that must be set for this choice to count.
    pub needs: Option<&'static str>,
    /// A language mod's (`Launcher::set_languages`), not one of the port's own.
    pub from_mod: bool,
}

#[derive(Clone, Debug)]
pub struct Opt {
    /// The settings file's key.
    pub id: &'static str,
    pub deck: Deck,
    pub kind: Kind,
    pub label: &'static str,
    /// What it does, plainly, with a little salt.
    pub help: &'static str,
    /// Toggle: its flag when on. File and Folder: the flag before the path.
    pub flag: Option<&'static str>,
    /// Toggle: its flag when off, where the game's own default is on.
    pub off_flag: Option<&'static str>,
    pub choices: Vec<Choice>,
    /// The value before anything is saved (the console's way).
    pub initial: &'static str,
    /// Flags that, given on the command line, decide this option instead (shown locked).
    pub owners: &'static [&'static str],
    /// Shows a "prototype" tag.
    pub prototype: bool,
    /// Shows a "beta" tag: finished enough to play through, and we want to hear how it goes.
    pub beta: bool,
    /// Shows a "demanding" tag, and `DEMANDING` under the row while it is on: a look as heavy as a
    /// new game's, which an old game's players don't expect.
    pub demanding: bool,
    /// An option that must be on (or set) for this one to count.
    pub needs: Option<&'static str>,
    /// Options this one can't be used with: an id ("cel_shade", on in any way) or an id and one
    /// of its values ("texture_filter=sharp"). The other way round too: while one of them is on,
    /// this one is greyed and makes no flag, and while this one is on, they are
    /// (`Launcher::blocker`). "!psx" is one way: this one does nothing while the other is on, so
    /// it is greyed then, and never greys the other.
    pub clashes: &'static [&'static str],
}

/// What a demanding option says while it is on.
pub const DEMANDING: &str = "The game is from 2002, but this effect isn't: it needs a strong, modern graphics card. If \
                             the game slows down, turn this off first, or lower Resolution and Smooth motion.";

/// The launcher's own settings, which make no flag.
pub const SHOW_EVERY_TIME: &str = "launcher.every_time";
/// The last version whose notes opened.
pub const SEEN_VERSION: &str = "launcher.seen_version";
/// "on": the launcher looks for a newer version as it opens (docs/launcher.md, "New versions").
#[cfg(feature = "new-version")]
pub const NEW_VERSIONS: &str = "launcher.new_versions";
/// "day" or "night" once the player has chosen the sky; until then it follows the system's.
#[cfg(feature = "screen")]
pub const SKY: &str = "launcher.sky";
/// "on": Cutscenes names the ones not reached yet too.
#[cfg(feature = "screen")]
pub const SHOW_ALL_SCENES: &str = "launcher.all_scenes";

/// What a row below leaves out.
const OPT: Opt = Opt {
    id: "",
    deck: Deck::Setup,
    kind: Kind::Toggle,
    label: "",
    help: "",
    flag: None,
    off_flag: None,
    choices: Vec::new(),
    initial: "",
    owners: &[],
    prototype: false,
    beta: false,
    demanding: false,
    needs: None,
    clashes: &[],
};

const fn choice(value: &'static str, label: &'static str, args: &'static str) -> Choice {
    Choice { value, label, args, needs: None, from_mod: false }
}

impl Choice {
    /// A language mod's, by its code and its own name. The rows hold names for as long as the
    /// launcher runs, so these are kept too: a handful, once for each scripts folder.
    pub(crate) fn language(code: &str, name: &str) -> Choice {
        let keep = |text: String| -> &'static str { Box::leak(text.into_boxed_str()) };
        Choice {
            value: keep(code.into()),
            label: keep(name.into()),
            args: keep(format!("--language {code}")),
            needs: Some("scripts"),
            from_mod: true,
        }
    }

    const fn needs(self, option: &'static str) -> Choice {
        Choice { needs: Some(option), ..self }
    }
}

/// Every option, in the order the decks list them. `android` is apart from the platform so the
/// preview tool can draw Android's launcher on a desktop.
pub(crate) fn make(platform: Platform, android: bool, handheld: bool) -> Vec<Opt> {
    let mut o = Vec::new();
    // Disc & Setup: what the game needs.
    o.push(Opt {
        id: "disc",
        deck: Deck::Setup,
        kind: Kind::File,
        label: "Disc image",
        help: "Your own copy of Skies of Arcadia Legends, from the US or the European disc (the \
               European one is new: tell us how it plays): .iso, .gcm, .rvz or .ciso. No disc, no \
               voyage.",
        flag: Some("--disc"),
        initial: "",
        owners: &["--disc"],
        ..OPT
    });
    o.push(Opt {
        id: "font",
        deck: Deck::Setup,
        kind: Kind::File,
        label: "System font",
        help: "The GameCube's own Western font, font_western.bin, which Dolphin keeps in its GC \
               folder. It lives in the console, not on the disc. Optional: without it the game uses a \
               free look-alike built in, and the game's own font draws almost everything anyway.",
        flag: Some("--font"),
        initial: "",
        owners: &["--font"],
        ..OPT
    });
    o.push(Opt {
        id: "eu_disc",
        deck: Deck::Setup,
        kind: Kind::File,
        label: "European disc",
        help: "Optional: Skies of Arcadia Legends from Europe, for its French, German and Spanish \
               (Text language, below). The game still runs from the disc above; if that one is the \
               European disc, it has them already. Import it once and the full image isn't needed \
               again.",
        flag: Some("--eu-disc"),
        initial: "",
        owners: &["--eu-disc"],
        ..OPT
    });
    o.push(Opt {
        id: "jp_disc",
        deck: Deck::Setup,
        kind: Kind::File,
        label: "Japanese disc",
        help: "Optional: Eternal Arcadia Legends, the Japanese GameCube disc, for its Japanese voices \
               (Sound, Voices) and text (Text language, below), or the fan translation of that disc \
               into Chinese. The game still runs from the disc above. Import it once and the full \
               image isn't needed again.",
        flag: Some("--jp-disc"),
        initial: "",
        owners: &["--jp-disc"],
        ..OPT
    });
    // Another language's text over the US disc (decisions 0046 and 0048, docs/language.md), each
    // from the disc that holds it. The launcher's fonts have no kanji, so Japanese and Chinese are
    // written in English.
    o.push(Opt {
        id: "language",
        deck: Deck::Setup,
        kind: Kind::Choice,
        label: "Text language",
        help: "The words on screen: dialogue, menus, items, battle messages and the words drawn in \
               pictures. French, German and Spanish come from the European disc, Japanese from the \
               Japanese disc, Chinese from the fan translation of that disc; greyed languages need \
               theirs, above. Languages made by players are mods, listed after \
               these. The voices are their own setting (Sound).",
        choices: vec![
            choice("en", "English", ""),
            choice("fr", "French", "--language fr").needs("eu_disc"),
            choice("de", "German", "--language de").needs("eu_disc"),
            choice("es", "Spanish", "--language es").needs("eu_disc"),
            choice("ja", "Japanese", "--language ja").needs("jp_disc"),
            choice("zh", "Chinese", "--language zh").needs("jp_disc"),
        ],
        initial: "en",
        owners: &["--language"],
        ..OPT
    });
    o.push(Opt {
        id: SHOW_EVERY_TIME,
        deck: Deck::Setup,
        kind: Kind::Toggle,
        label: "Open this launcher every time",
        help: "Off: the game sails straight to the title with these settings. Hold Shift, or a \
               controller's Select (View, Back) button, as it starts (or start it with --launcher) to \
               come back here.",
        initial: "on",
        ..OPT
    });

    // Graphics.
    o.push(Opt {
        id: "widescreen",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Widescreen",
        help: "Fills a wide window: more sky at the sides, and the gauges and menu panels out at the \
               edges where the console had them. The sky was always wider than 4:3.",
        flag: Some("--widescreen"),
        initial: if handheld { "on" } else { "off" },
        owners: &["--widescreen"],
        ..OPT
    });
    if platform != Platform::Android {
        // Full screen is SDL's borderless kind, the desktop's own resolution; F11 switches during
        // play (src/host/vi.c). A handheld starts full screen.
        o.push(Opt {
            id: "display",
            deck: Deck::Graphics,
            kind: Kind::Choice,
            label: "Window or full screen",
            help: "Full screen covers the whole display without a border, at the display's own \
                   resolution, so switching away is instant. F11 swaps between the two while you play.",
            choices: vec![
                choice("window", "Window", "--windowed"),
                choice("fullscreen", "Full screen (borderless)", "--fullscreen"),
            ],
            initial: if handheld { "fullscreen" } else { "window" },
            owners: &["--fullscreen", "--windowed"],
            ..OPT
        });
    }
    // Resolution (src/features/graphics/render_options.cpp): aurora's frame buffer scaled from the
    // GameCube's 640x480 at the window's shape, then fitted to the window.
    o.push(Opt {
        id: "resolution",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Resolution",
        help: "How many lines the picture is drawn with before it is fitted to the window. 2x to 4x \
               the GameCube's 480 draw it bigger and shrink it to fit, which smooths every edge if \
               the graphics card can keep up; 1x is the console's own 480 lines, crisp and easy on a \
               handheld.",
        choices: vec![
            choice("window", "Match the window", ""),
            choice("1", "1x (480 lines)", "--resolution 1"),
            choice("2", "2x", "--resolution 2"),
            choice("3", "3x", "--resolution 3"),
            choice("4", "4x", "--resolution 4"),
        ],
        initial: "window",
        owners: &["--resolution"],
        ..OPT
    });
    if platform != Platform::Mac {
        // The renderer (aurora's backend), chosen as aurora opens the window: main reads it from
        // here before the launcher opens, and a change restarts the game (src/app/main.c). A Mac
        // has only Metal.
        o.push(Opt {
            id: "renderer",
            deck: Deck::Graphics,
            kind: Kind::Choice,
            label: "Renderer",
            help: if platform == Platform::Android {
                "Which graphics API draws the game. Automatic picks the best one the device has. \
                 Try the other if the screen stays black or the game closes as it starts; it takes \
                 effect the next time the game starts, and one that fails to start puts this back \
                 to Automatic."
            } else {
                "Which graphics API draws the game. Automatic picks the best one the system has. \
                 Try another if the screen stays black or the game closes as it starts: the game \
                 restarts with it, and one that fails to start puts this back to Automatic."
            },
            choices: {
                let mut choices = vec![choice("auto", "Automatic", "")];
                if platform == Platform::Windows {
                    choices.push(choice("d3d12", "Direct3D 12", "--renderer d3d12"));
                    choices.push(choice("d3d11", "Direct3D 11", "--renderer d3d11"));
                }
                choices.push(choice("vulkan", "Vulkan", "--renderer vulkan"));
                match platform {
                    Platform::Android => choices.push(choice("opengles", "OpenGL ES", "--renderer opengles")),
                    Platform::Linux => choices.push(choice("opengl", "OpenGL", "--renderer opengl")),
                    Platform::Mac | Platform::Windows => {}
                }
                choices
            },
            initial: "auto",
            owners: &["--renderer"],
            ..OPT
        });
    }
    // V-Sync (src/app/main.c's vsync_wanted): on by default on the Mac, where presenting without
    // it tore in full screen; elsewhere the VI layer paces the frames
    // and aurora presents in mailbox mode, which never tears.
    if platform == Platform::Mac {
        o.push(Opt {
            id: "vsync",
            deck: Deck::Graphics,
            kind: Kind::Toggle,
            label: "V-Sync",
            help: "Each picture waits for the display's next refresh, so a fast camera pan never tears. \
                   Off shows each picture the moment it is drawn: a hair less delay, and a tear line in \
                   fast pans.",
            initial: "on",
            owners: &["--vsync", "--no-vsync"],
            off_flag: Some("--no-vsync"),
            ..OPT
        });
    } else {
        o.push(Opt {
            id: "vsync",
            deck: Deck::Graphics,
            kind: Kind::Toggle,
            label: "V-Sync",
            help: "Each picture waits for the display's next refresh. Off still never tears where the \
                   graphics driver can swap pictures in between refreshes (most can), with a hair less \
                   delay; turn it on if a fast camera pan shows a tear line.",
            flag: Some("--vsync"),
            initial: "off",
            owners: &["--vsync", "--no-vsync"],
            ..OPT
        });
    }
    // Display sync (src/host/vi.c, docs/display-sync.md): on by default; it does anything only
    // where the system times its display's refreshes (Android, the Mac, Windows).
    o.push(Opt {
        id: "display_sync",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Sync to display",
        help: "Ticks the game on the display's own refreshes when they are within a hair of the \
               GameCube's (0.17% faster on a 60 Hz screen, the sound with it), so no picture is held \
               a refresh longer every ten seconds. Off keeps the GameCube's exact clock.",
        initial: "on",
        owners: &["--display-sync", "--no-display-sync"],
        off_flag: Some("--no-display-sync"),
        ..OPT
    });
    o.push(Opt {
        id: "hud_aspect",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Gauges and panels reach",
        help: "How far out the gauges and menu panels go on a wide screen. On an ultrawide, 21:9 \
               keeps them within sight of the middle; the sky still fills it all.",
        choices: vec![
            choice("21:9", "21:9", ""),
            choice("16:9", "16:9", "--hud-aspect 16:9"),
            choice("full", "The whole screen", "--hud-aspect full"),
        ],
        initial: "21:9",
        owners: &["--hud-aspect"],
        needs: Some("widescreen"),
        ..OPT
    });
    o.push(Opt {
        id: "cutscene_bars",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Cutscene framing",
        help: "Some scenes were only built as far as the old square screen showed, so a wide one sees \
               where the set stops. Those shots zoom in a little so the set fills the screen, or \
               every cutscene can play at 4:3 with black bars at the sides.",
        choices: vec![
            choice("listed", "Zoom where the set runs out", ""),
            choice("all", "Every cutscene at 4:3", "--cutscene-bars all"),
            choice("none", "Never (show the edges)", "--cutscene-bars none"),
        ],
        initial: "listed",
        owners: &["--cutscene-bars"],
        needs: Some("widescreen"),
        ..OPT
    });
    // The letterbox (src/features/graphics/widescreen.c, docs/widescreen.md): the two black bars
    // some cutscenes draw over the top and bottom of the picture.
    o.push(Opt {
        id: "letterbox",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Cutscene letterbox",
        help: "The black bars above and below some cutscenes, like the intro that plays when the \
               title screen sits idle. Hidden lets the picture and its effects fill the wide screen.",
        choices: vec![
            choice("shown", "Shown", ""),
            choice("hidden", "Hidden", "--no-letterbox"),
        ],
        initial: "shown",
        owners: &["--no-letterbox"],
        needs: Some("widescreen"),
        ..OPT
    });
    o.push(Opt {
        id: "fps",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Smooth motion",
        help: "Draws in-between pictures so the camera and models glide. Looks only: the game still \
               thinks 30 times a second. Match the display draws as many as the screen refreshes for \
               (165 Hz, 240 Hz and the rest), in whole steps of 30.",
        choices: vec![
            choice("30", "30 (as built)", ""),
            choice("60", "60", "--fps 60"),
            choice("90", "90", "--fps 90"),
            choice("120", "120", "--fps 120"),
            choice("144", "144", "--fps 144"),
            choice("display", "Match the display", "--fps display"),
        ],
        initial: "30",
        owners: &["--fps", "--fps-lead"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "fps_lead",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Run ahead of the tick",
        help: "Shows each moment as soon as it is drawn and carries the motion on, which cuts a frame \
               of delay. Something that stops sharply can overshoot a hair.",
        initial: "off",
        owners: &["--fps", "--fps-lead"],
        prototype: true,
        needs: Some("fps"),
        ..OPT
    });
    o.push(Opt {
        id: "quick_controls",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Quicker controls",
        help: "The ship, Vyse on foot and the camera behind them answer the stick between the game's own \
               steps, so they follow your hand sooner. The game itself plays the same. Turn it off and on \
               while you play in the cheats menu's Tools page.",
        flag: Some("--quick-controls"),
        initial: "off",
        owners: &["--quick-controls"],
        prototype: true,
        needs: Some("fps"),
        ..OPT
    });
    o.push(Opt {
        id: "show_fps",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Show FPS",
        help: "A small counter in the top corner: the pictures shown each second.",
        flag: Some("--show-fps"),
        initial: "off",
        owners: &["--show-fps"],
        ..OPT
    });
    // On Android the game merges by default (src/app/main.c), so off says so.
    o.push(Opt {
        id: "merge_draws",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Fewer draws",
        help: "Sends the scenery to the GPU in big batches instead of thousands of small pieces: a \
               busy village runs about twice as fast on a handheld. Texture detail can differ by a \
               shade along a few edges.",
        flag: Some("--merge-draws"),
        initial: if android { "on" } else { "off" },
        owners: &["--merge-draws", "--no-merge-draws"],
        off_flag: if android { Some("--no-merge-draws") } else { None },
        ..OPT
    });
    // A dual-screen handheld's second display (the AYN Thor's bottom screen): the chart, the
    // party, the bag and the battle (src/features/companion). Nothing shows without one.
    if android {
        o.push(Opt {
            id: "companion",
            deck: Deck::Graphics,
            kind: Kind::Toggle,
            label: "Second screen",
            help: "For a handheld with two screens. The bottom one shows the map or the world chart, the \
                   party, your items and a journal, and in battle the foes' HP and weaknesses.",
            flag: Some("--companion"),
            initial: "off",
            owners: &["--companion"],
            ..OPT
        });
    }
    // Anti-aliasing and texture filtering (src/features/graphics/render_options.cpp, the
    // itsendymion/aurora fork's aurora_set_msaa and aurora_set_texture_filtering).
    o.push(Opt {
        id: "msaa",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Anti-aliasing (MSAA)",
        help: "Smooths the jagged steps along rigging, masts, rails and hull edges. Can't be used \
               with cel shading's ink, Valkyria, sun shafts or real clouds, which read the shape of \
               the scene from a picture MSAA doesn't keep.",
        choices: vec![
            choice("off", "Off", ""),
            choice("4", "4x", "--msaa 4"),
        ],
        initial: "off",
        owners: &["--msaa"],
        clashes: &["cel_shade=on", "cel_shade=lines", "valkyria", "god_rays", "real_clouds", "weather"],
        ..OPT
    });
    // The console's own vertical filter (src/features/graphics/soften.cpp).
    o.push(Opt {
        id: "soften",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "GameCube softening",
        help: "Blurs the picture slightly from top to bottom, menus and all, the way a GameCube does \
               on its way to the TV. Off is sharper than the GameCube ever was.",
        flag: Some("--soften"),
        initial: "off",
        owners: &["--soften"],
        ..OPT
    });
    o.push(Opt {
        id: "texture_filter",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Texture filtering",
        help: "How the 3D world's textures blend between their pixels. Sharp keeps every pixel crisp, \
               a retro look; Smooth blends the few the game leaves blocky. Menus and text stay as \
               they are.",
        choices: vec![
            choice("game", "As the game sets it", ""),
            choice("sharp", "Sharp", "--texture-filter sharp"),
            choice("smooth", "Smooth", "--texture-filter smooth"),
        ],
        initial: "game",
        owners: &["--texture-filter"],
        clashes: &["!psx"],
        ..OPT
    });
    o.push(Opt {
        id: "anisotropy",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Anisotropic filtering",
        help: "Keeps decks and floors clean where they run away from the camera at a slant, instead \
               of breaking into grain. Shows most at Resolution 1x or 2x, and costs next to nothing.",
        choices: vec![
            choice("off", "Off (as built)", ""),
            choice("2", "2x", "--anisotropy 2"),
            choice("4", "4x", "--anisotropy 4"),
            choice("8", "8x", "--anisotropy 8"),
            choice("16", "16x", "--anisotropy 16"),
        ],
        initial: "off",
        owners: &["--anisotropy"],
        clashes: &["texture_filter=sharp", "!psx"],
        ..OPT
    });
    o.push(Opt {
        id: "bloom",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Bloom",
        help: "A glow round the bright, colourful things: Moon Stones, spells, lamps and fire. Menus \
               and text never glow.",
        choices: vec![
            choice("off", "Off", ""),
            choice("subtle", "Subtle", "--bloom=subtle"),
            choice("dreamy", "Dreamy", "--bloom=dreamy"),
        ],
        initial: "off",
        owners: &["--bloom"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "cel_shade",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Cel shading",
        help: "Ink outlines round models and light in flat bands, like a storybook.",
        choices: vec![
            choice("off", "Off", ""),
            choice("on", "Storybook", "--cel-shade"),
            choice("lines", "Ink only", "--cel-shade=lines"),
            choice("bands", "Bands only", "--cel-shade=bands"),
        ],
        initial: "off",
        owners: &["--cel-shade"],
        prototype: true,
        ..OPT
    });
    // The inks are drawn at the full picture's size from normals the 240-line look doesn't keep:
    // they break into dashes and specks (Mac, 2026-12-20, docs/graphics-options.md).
    o.push(Opt {
        id: "psx",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "PlayStation look",
        help: "Skies as a 1999 PlayStation game: 240 lines, dithered colour and crunchy textures. \
               Wobbly adds the console's jittering polygons and swimming textures. Menus and text \
               stay sharp.",
        choices: vec![
            choice("off", "Off", ""),
            choice("on", "Wobbly", "--psx"),
            choice("steady", "Steady", "--psx=steady"),
        ],
        initial: "off",
        owners: &["--psx"],
        prototype: true,
        clashes: &["cel_shade=on", "cel_shade=lines", "valkyria"],
        ..OPT
    });
    o.push(Opt {
        id: "valkyria",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Valkyria",
        help: "The world as a coloured sketch on paper: soft painted colour, pencil lines, hatching \
               in the shadows and a paper border, after Valkyria Chronicles (where Vyse and Aika once \
               turned up).",
        flag: Some("--valkyria"),
        initial: "off",
        owners: &["--valkyria"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "bump_map",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Relief",
        help: "Panels, rivets and grooves painted into the textures catch the light as if they stood \
               out.",
        choices: vec![
            choice("off", "Off", ""),
            choice("subtle", "Subtle", "--bump-map=subtle"),
            choice("on", "Carved", "--bump-map"),
            choice("strong", "Deep", "--bump-map=strong"),
            choice("shiny", "Polished", "--bump-map=strong,shiny"),
        ],
        initial: "off",
        owners: &["--bump-map"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "textures",
        deck: Deck::Graphics,
        kind: Kind::Folder,
        label: "Texture pack",
        help: "A folder of repainted textures, named the way Dolphin names custom textures \
               (tex1_...): PNGs, or a compressed copy of them (tools/textures/compress.py) that loads \
               faster.",
        flag: Some("--textures"),
        initial: "",
        owners: &["--textures"],
        ..OPT
    });
    // The Dreamcast's textures and the cigar (docs/restorations.md).
    o.push(Opt {
        id: "dreamcast_textures",
        deck: Deck::Graphics,
        kind: Kind::Folder,
        label: "Dreamcast textures",
        help: "What the GameCube release painted over, as it first was: Vigoro's shirt, Belleza's \
               dancer's costume, the drinks and the faces of those who had a few. And the effects it \
               shrank, full size.",
        flag: Some("--dreamcast-textures"),
        initial: "",
        owners: &["--dreamcast-textures"],
        ..OPT
    });
    // The faces and the clouds have switches of their own, which take them out of whichever of
    // these is picked (main.c).
    o.push(Opt {
        id: "dreamcast_textures_kinds",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Which Dreamcast textures",
        help: "The originals are the pictures that were changed, and show over a texture pack's. The \
               full-size ones are sharper copies, mostly of battle effects; a texture pack's own come \
               first.",
        choices: vec![
            choice("both", "Both", ""),
            choice("originals", "Originals", "--dreamcast-textures-use originals,faces,clouds"),
            choice("full-size", "Full size", "--dreamcast-textures-use full-size,faces,clouds"),
        ],
        initial: "both",
        owners: &["--dreamcast-textures-use"],
        needs: Some("dreamcast_textures"),
        ..OPT
    });
    o.push(Opt {
        id: "dreamcast_faces",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Dreamcast faces",
        help: "The Dreamcast's own faces, where the GameCube squeezed them and smudged the eyes: the \
               64-pixel faces in the field and the crew's in battle, with every blink and grin. Faces \
               Legends drew again bigger stay. An import older than this switch lacks them: import \
               again.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off", "--no-dreamcast-faces"),
        ],
        initial: "on",
        owners: &["--no-dreamcast-faces", "--dreamcast-textures-use"],
        needs: Some("dreamcast_textures"),
        ..OPT
    });
    o.push(Opt {
        id: "dreamcast_clouds",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Dreamcast intro clouds",
        help: "The night sky's clouds round Fina's ship in the opening, and other skies like Valua's, \
               soft as on the Dreamcast: the GameCube's have half the shades of see-through and look \
               blotchy. An import older than this switch lacks them: import again.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off", "--no-dreamcast-clouds"),
        ],
        initial: "on",
        owners: &["--no-dreamcast-clouds", "--dreamcast-textures-use"],
        needs: Some("dreamcast_textures"),
        ..OPT
    });
    o.push(Opt {
        id: "dreamcast_victory_pose",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Gilder's smoking victory pose",
        help: "Win a battle with someone hurt and Gilder may light a cigar, as on the Dreamcast, where Legends \
               gave him his parrot. Both stay in the game: it's a coin toss. Only the Japanese discs have the \
               pose, and an import older than this switch lacks it: import again.",
        flag: Some("--dreamcast-victory-pose"),
        initial: "on",
        owners: &["--dreamcast-victory-pose"],
        needs: Some("dreamcast_textures"),
        ..OPT
    });
    // The fog, the cigars, the costume and the scenes start on, unlike the console's way the other
    // rows begin with (Endymion, 2026-12-21): they are the scenes as first made, and need nothing
    // imported, so a player sees them without having to know to look. The game's own flags stay
    // off without the launcher, so scripted runs and Dolphin comparisons are Legends' as before.
    o.push(Opt {
        id: "dreamcast_fog",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Dreamcast fog",
        help: "The fog the scenes ask for, which Legends' code skips: the opening's night flight \
               sinks into the night's navy, burning Nasr into the dark, Alfonso's escape into black, \
               as on the Dreamcast. Off shows them as the GameCube did. Nothing to import.",
        flag: Some("--dreamcast-fog"),
        initial: "on",
        owners: &["--dreamcast-fog"],
        ..OPT
    });
    o.push(Opt {
        id: "cigar",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Cigars",
        help: "Gilder lights up when you first meet him, as he did on the Dreamcast: the cigar, its \
               smoke and all. His parrot, Vyse's father Dyne, a man in Nasrad and two merchants have \
               theirs too. Off is the GameCube's cut. Nothing to import.",
        flag: Some("--cigar"),
        initial: "on",
        owners: &["--cigar"],
        ..OPT
    });
    o.push(Opt {
        id: "dreamcast_dancer",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Belleza's dancer costume",
        help: "The sheer trousers of the costume Belleza dances in, which the GameCube version made \
               solid. The changed top is one of the Dreamcast textures. Nothing to import.",
        flag: Some("--dreamcast-dancer"),
        initial: "on",
        owners: &["--dreamcast-dancer"],
        ..OPT
    });
    o.push(Opt {
        id: "dreamcast_scenes",
        deck: Deck::Graphics,
        kind: Kind::Toggle,
        label: "Dreamcast scenes",
        help: "What the GameCube version cut from two scenes: the blood in one near the story's end, \
               and a Nasr merchant's greeting, word and gesture. Nothing to import.",
        flag: Some("--dreamcast-scenes"),
        initial: "on",
        owners: &["--dreamcast-scenes"],
        ..OPT
    });
    // The US English text's fixes (docs/restorations.md), on by default.
    o.push(Opt {
        id: "text_fixes",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Text fixes",
        help: "Puts right a typo in the English text: Gilder's name, spelled \"Giler\" on one line \
               aboard the Delphinus. Your disc is not changed.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off", "--no-text-fixes"),
        ],
        initial: "on",
        owners: &["--no-text-fixes"],
        ..OPT
    });
    o.push(Opt {
        id: "title_logo",
        deck: Deck::Graphics,
        kind: Kind::Choice,
        label: "Title logo",
        help: "Which logo greets you at the title screen.",
        choices: vec![
            choice("eternal", "Eternal", ""),
            choice("legends", "Legends", "--legacy-title-logo"),
        ],
        initial: "eternal",
        owners: &["--legacy-title-logo", "--title-logo-scale"],
        ..OPT
    });

    // Gameplay.
    o.push(Opt {
        id: "save_anywhere",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Save anywhere",
        help: "L + R + Z (Q + W + D on the keyboard) opens the save menu wherever the field menu \
               could open. Even halfway up a dungeon.",
        flag: Some("--save-anywhere"),
        initial: "off",
        owners: &["--save-anywhere"],
        ..OPT
    });
    o.push(Opt {
        id: "load_where_saved",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Load where you saved",
        help: "Loading a save puts you back on the spot you saved on, facing the same way, with the \
               camera as it was, instead of at the place's save point.",
        flag: Some("--load-where-saved"),
        initial: "off",
        owners: &["--load-where-saved"],
        ..OPT
    });
    // On from the start, unlike the console's way the other rows begin with (Endymion,
    // 2026-11-21): a player has no recordings for the card question to keep.
    o.push(Opt {
        id: "save_files",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Save files",
        help: "Saving and Continue go straight to your saves, no memory card to pick, and L and R \
               turn pages: 98 saves instead of the card's 7. The first 7 are the card's own.",
        flag: Some("--save-files"),
        initial: "on",
        owners: &["--save-files"],
        ..OPT
    });
    // On from the start as well: it is there for the player who never looked at this list
    // (docs/decisions/0063-automatic-saves.md).
    o.push(Opt {
        id: "auto_save",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Automatic saves",
        help: "Every few minutes the game saves by itself, in places of its own: three save states beside \
               yours, and three saves on Continue's Automatic page. Your own saves are never touched.",
        flag: Some("--auto-save"),
        initial: "on",
        owners: &["--auto-save"],
        ..OPT
    });
    o.push(Opt {
        id: "import_card",
        deck: Deck::Gameplay,
        kind: Kind::File,
        label: "Bring saves from Dolphin",
        help: "A Dolphin memory card (.raw) or a .gci, from the US or European game: its Skies saves join yours as the game starts, \
               each in a free file. Nothing is overwritten, and a save already here is skipped.",
        flag: Some("--import-card"),
        initial: "",
        owners: &["--import-card"],
        ..OPT
    });
    o.push(Opt {
        id: "encounters",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Random battles",
        help: "Whether pirates, monsters and the occasional angry bird jump you as you travel. L + R \
               + Start changes it during play, on foot and on the world map separately.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off at the start", "--no-encounters"),
        ],
        initial: "on",
        owners: &["--no-encounters", "--encounters-from"],
        ..OPT
    });
    o.push(Opt {
        id: "battles",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Battles",
        help: "Unsinkable keeps the party at full HP. Breezy also leaves every enemy one hit from \
               defeat, in ship battles too.",
        choices: vec![
            choice("normal", "As written", ""),
            choice("invincible", "Unsinkable", "--invincible"),
            choice("easy", "Breezy", "--easy-battles"),
        ],
        initial: "normal",
        owners: &["--easy-battles", "--invincible", "--invincible-from", "--sparring-from"],
        ..OPT
    });
    // Rates (src/features/cheats/rates.c): 1x is the console's; the cheats menu's second page
    // changes them during play.
    o.push(Opt {
        id: "encounter_rate",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "How often battles find you",
        help: "2x means twice as many random battles for the same distance travelled, on foot and in \
               the sky alike. The cheats menu (X for its rates page) sets the two apart.",
        choices: vec![
            choice("0.25", "1/4x", "--encounter-rate 0.25"),
            choice("0.5", "1/2x", "--encounter-rate 0.5"),
            choice("1", "As written", ""),
            choice("2", "2x", "--encounter-rate 2"),
            choice("3", "3x", "--encounter-rate 3"),
            choice("4", "4x", "--encounter-rate 4"),
        ],
        initial: "1",
        owners: &["--encounter-rate"],
        ..OPT
    });
    o.push(Opt {
        id: "hold_b",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Hold B to avoid battles",
        help: "While B is held, no random battle starts. Let go and the danger picks up where it left \
               off.",
        flag: Some("--hold-b-skips-battles"),
        initial: "off",
        owners: &["--hold-b-skips-battles"],
        ..OPT
    });
    o.push(Opt {
        id: "exp_rate",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Experience",
        help: "What each crew member earns from a won battle, on foot or ship to ship.",
        choices: vec![
            choice("off", "None", "--exp-rate off"),
            choice("0.5", "1/2x", "--exp-rate 0.5"),
            choice("1", "As written", ""),
            choice("2", "2x", "--exp-rate 2"),
            choice("3", "3x", "--exp-rate 3"),
            choice("4", "4x", "--exp-rate 4"),
        ],
        initial: "1",
        owners: &["--exp-rate"],
        ..OPT
    });
    o.push(Opt {
        id: "magic_exp_rate",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Magic experience",
        help: "What each battle teaches the Moon Stones, so new spells come sooner or later.",
        choices: vec![
            choice("off", "None", "--magic-exp-rate off"),
            choice("0.5", "1/2x", "--magic-exp-rate 0.5"),
            choice("1", "As written", ""),
            choice("2", "2x", "--magic-exp-rate 2"),
            choice("3", "3x", "--magic-exp-rate 3"),
            choice("4", "4x", "--magic-exp-rate 4"),
        ],
        initial: "1",
        owners: &["--magic-exp-rate"],
        ..OPT
    });
    o.push(Opt {
        id: "gold_rate",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Gold",
        help: "The gold a won battle leaves in the party's purse. Shop prices stay put.",
        choices: vec![
            choice("off", "None", "--gold-rate off"),
            choice("0.5", "1/2x", "--gold-rate 0.5"),
            choice("1", "As written", ""),
            choice("2", "2x", "--gold-rate 2"),
            choice("3", "3x", "--gold-rate 3"),
            choice("4", "4x", "--gold-rate 4"),
        ],
        initial: "1",
        owners: &["--gold-rate"],
        ..OPT
    });
    o.push(Opt {
        id: "quick_ladders",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Quick ladders",
        help: "Climbs ladders and ropes twice as fast. Every rung still ends where the console's \
               does, so Vyse steps off right where he always has.",
        flag: Some("--quick-ladders"),
        initial: "off",
        owners: &["--quick-ladders"],
        ..OPT
    });
    o.push(Opt {
        id: "quick_doors",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Quick doors",
        help: "Fast-forwards the doors and exits you go through, as fast-forward does: the music \
               keeps its tempo and pitch.",
        choices: vec![
            choice("off", "Off", ""),
            choice("on", "2x", "--quick-doors"),
            choice("3", "3x", "--quick-doors=3"),
            choice("4", "4x", "--quick-doors=4"),
        ],
        initial: "off",
        owners: &["--quick-doors"],
        ..OPT
    });
    o.push(Opt {
        id: "quick_diving",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Quick diving",
        help: "The diving suit walks as fast as Vyse does on dry land. Mt. Kazai's flooded halls, \
               without the wading.",
        flag: Some("--quick-diving"),
        initial: "off",
        owners: &["--quick-diving"],
        ..OPT
    });
    o.push(Opt {
        id: "quick_moonfish",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Feed several Moonfish at once",
        help: "At Doc's, one feeding gives Maria's bird all the Moonfish you carry, up to its next \
               change or story scene. Every fish's gift still comes.",
        flag: Some("--quick-moonfish"),
        initial: "off",
        owners: &["--quick-moonfish"],
        ..OPT
    });
    o.push(Opt {
        id: "auto_dialogue",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Auto-advance dialogue",
        help: "Turns the page after the text finishes. Longer pages get more time, or pick a fixed \
               three seconds. A still advances immediately. Choices always wait for you. Click the \
               left stick, press F7 or tap Auto on a touch screen to pause and resume.",
        choices: vec![
            choice("off", "Off", ""),
            choice("slow", "Slow", "--auto-dialogue slow"),
            choice("normal", "Normal", "--auto-dialogue normal"),
            choice("fast", "Fast", "--auto-dialogue fast"),
            choice("fixed", "3 seconds", "--auto-dialogue fixed"),
        ],
        initial: "off",
        owners: &["--auto-dialogue"],
        ..OPT
    });
    // Fast-forward (src/features/fastforward, docs/fast-forward.md): the ticks faster, the sound
    // at real time. Off by default.
    o.push(Opt {
        id: "fast_forward",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Fast-forward while held",
        help: "Hold L1 (LB) or Tab and the game races ahead, anywhere: battles, cutscenes, the open \
               sky. Let go and it's back to normal. The music keeps its tempo and pitch.",
        choices: vec![
            choice("off", "Off", ""),
            choice("2", "2x", "--fast-forward 2"),
            choice("3", "3x", "--fast-forward 3"),
            choice("4", "4x", "--fast-forward 4"),
        ],
        initial: "off",
        owners: &["--fast-forward"],
        ..OPT
    });
    o.push(Opt {
        id: "battle_speed",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Battle speed",
        help: "Every battle, on foot or ship to ship, plays this much faster. Click the right stick \
               (or press `) to switch it off and on mid-fight. The music keeps its tempo and pitch.",
        choices: vec![
            choice("1", "As written", ""),
            choice("2", "2x", "--battle-speed 2"),
            choice("3", "3x", "--battle-speed 3"),
            choice("4", "4x", "--battle-speed 4"),
        ],
        initial: "1",
        owners: &["--battle-speed"],
        ..OPT
    });
    // The spell skip (src/features/fastforward/spell_skip.cpp, docs/fast-forward.md).
    o.push(Opt {
        id: "skip_spells",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Skip spells with Start",
        help: "Press Start during a spell, an item or an enemy's special and it's over in a blink, \
               the way Start skips an S-move; in a ship battle, the whole turn. It plays out fast \
               behind a dark screen, so every hit and roll is the same.",
        flag: Some("--skip-spells"),
        initial: "off",
        owners: &["--skip-spells"],
        ..OPT
    });
    // Battle buttons (src/features/controls/battle_buttons.c, docs/controls.md).
    o.push(Opt {
        id: "battle_buttons",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "A button for every battle command",
        help: "No more turning the wheel: each command shows the button that picks it. Guard, Items, \
               Magic and S-Move are one press away, with Focus and Run on the D-pad. Ship battles \
               too, and there the D-pad also picks a command's turn on the grid. The stick still works.",
        flag: Some("--battle-buttons"),
        initial: "off",
        owners: &["--battle-buttons"],
        ..OPT
    });
    // The battle bar (src/features/controls/battle_bar.c, docs/controls.md).
    o.push(Opt {
        id: "battle_bar",
        deck: Deck::Gameplay,
        kind: Kind::Toggle,
        label: "Mouse and touch battles",
        help: "Battles get a layout made for a mouse or a finger: every command along the bottom, an \
               enemy attacked by clicking it, and a ship's cannons dragged onto the turn grid. A \
               controller brings the original wheel back.",
        flag: Some("--battle-bar"),
        initial: "off",
        owners: &["--battle-bar"],
        ..OPT
    });
    o.push(Opt {
        id: "battle_bar_theme",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Mouse and touch battles' look",
        help: "What the bar along the bottom is made of: an airship's brass and blue steel, a \
               captain's desk with parchment on dark wood, night-blue glass with silver moons, or \
               plain panels.",
        choices: vec![
            choice("brass", "Brass", ""),
            choice("chart", "Sea chart", "--battle-bar-theme chart"),
            choice("moonlit", "Moonlit", "--battle-bar-theme moonlit"),
            choice("plain", "Plain", "--battle-bar-theme plain"),
        ],
        initial: "brass",
        owners: &["--battle-bar-theme"],
        ..OPT
    });
    o.push(Opt {
        id: "battle_bar_place",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Mouse and touch battles' layout",
        help: "Where the commands are in battles on foot. At the sides, the party is on the left and the \
               commands on the right, so the fight shows from top to bottom; it needs a wide picture. \
               Automatic does that when you touch a screen as wide as a phone's. Ship battles keep \
               the bar along the bottom.",
        choices: vec![
            choice("auto", "Automatic", ""),
            choice("bottom", "Along the bottom", "--battle-bar-place bottom"),
            choice("sides", "At the sides", "--battle-bar-place sides"),
        ],
        initial: "auto",
        owners: &["--battle-bar-place"],
        ..OPT
    });
    o.push(Opt {
        id: "camera_control",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Camera control",
        help: "On foot, the right stick's up and down tilts the camera and the D-pad's up and down \
               zooms (Vyse walks with the stick). L + R puts it back behind him. Fixed cameras stay \
               fixed.",
        choices: vec![
            choice("off", "Off", ""),
            choice("on", "On", "--camera-control"),
            choice("inverted", "Inverted tilt", "--camera-control=inverted"),
        ],
        initial: "off",
        owners: &["--camera-control"],
        ..OPT
    });
    // The mouse camera (src/features/camera/mouse_camera.c, docs/camera-control.md), where there is a mouse.
    if !android {
        // The pointer stays, clicks act (src/features/controls/mouse_click.c, docs/controls.md).
        o.push(Opt {
            id: "click_to_interact",
            deck: Deck::Gameplay,
            kind: Kind::Choice,
            label: "Click to interact",
            help: "Play with the pointer on the screen. A left click talks, opens and lands, moves conversations on \
                   and picks lines in menus and shops; a right click goes back. Hold the right button and move \
                   the mouse to look around.",
            choices: vec![choice("off", "Off", ""), choice("on", "On", "--click-to-interact")],
            initial: "off",
            owners: &["--click-to-interact"],
            ..OPT
        });
        o.push(Opt {
            id: "mouse_camera",
            deck: Deck::Gameplay,
            kind: Kind::Choice,
            label: "Mouse camera",
            help: "Move the mouse to look around Vyse on foot, and around your ship while you fly. Behind the \
                   ship the view swings back when you let it rest. A left click talks, opens and moves \
                   conversations on, as A does. The pointer comes back for menus, conversations and \
                   battles. With Click to interact on, the right button has to be held. A controller works as it did.",
            choices: vec![
                choice("off", "Off", ""),
                choice("on", "On", "--mouse-camera"),
                choice("inverted", "Inverted up and down", "--mouse-camera=inverted"),
            ],
            initial: "off",
            owners: &["--mouse-camera"],
            ..OPT
        });
        o.push(Opt {
            id: "mouse_sensitivity",
            deck: Deck::Gameplay,
            kind: Kind::Choice,
            label: "Mouse sensitivity",
            help: "How far the mouse turns the camera for the same move of your hand.",
            choices: vec![
                choice("25", "25%", "--mouse-sensitivity 25"),
                choice("50", "50%", "--mouse-sensitivity 50"),
                choice("75", "75%", "--mouse-sensitivity 75"),
                choice("100", "100%", ""),
                choice("150", "150%", "--mouse-sensitivity 150"),
                choice("200", "200%", "--mouse-sensitivity 200"),
                choice("300", "300%", "--mouse-sensitivity 300"),
            ],
            initial: "100",
            owners: &["--mouse-sensitivity"],
            ..OPT
        });
    }
    // Field of view (src/features/camera/camera_control.c, docs/camera-control.md).
    o.push(Opt {
        id: "field_of_view",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Field of view",
        help: "See more of the world at once, on foot, at sea and in battle. Change it mid-game from \
               the cheats menu's Tools page (L + R + Start, then Y).",
        choices: vec![
            choice("100", "As the game has it", ""),
            choice("110", "110%", "--field-of-view 110"),
            choice("120", "120%", "--field-of-view 120"),
            choice("130", "130%", "--field-of-view 130"),
        ],
        initial: "100",
        owners: &["--field-of-view"],
        ..OPT
    });
    // Photo mode (src/features/photo/photo_mode.cpp, docs/photo-mode.md), on by default.
    o.push(Opt {
        id: "photo_mode",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Photo mode",
        help: "L + R + Y (or P) freezes the moment and hands you a free camera: fly out of the room, \
               zoom, roll, hide the HUD, and press A to save the picture. F12 saves a screenshot any \
               time.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off", "--no-photo-mode"),
        ],
        initial: "on",
        owners: &["--no-photo-mode"],
        ..OPT
    });
    // Save states (src/features/savestate, docs/save-states.md), on by default.
    o.push(Opt {
        id: "save_states",
        deck: Deck::Gameplay,
        kind: Kind::Choice,
        label: "Save states",
        help: "Keep any moment and go back to it, even mid-battle: F5 saves and F8 loads. L + R + X \
               (or F6) shows nine slots, each with its picture. A state only loads in the version \
               that made it, so keep saving in the game too.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off", "--no-save-states"),
        ],
        initial: "on",
        owners: &["--no-save-states"],
        ..OPT
    });

    // Sound.
    o.push(Opt {
        id: "dreamcast_music",
        deck: Deck::Sound,
        kind: Kind::Folder,
        label: "Dreamcast soundtrack",
        help: "The Dreamcast's music in place of the GameCube's: richer instruments and the original \
               mix. Import it from your own Dreamcast discs, or choose a folder dcaudio made.",
        flag: Some("--dreamcast-music"),
        initial: "",
        owners: &["--dreamcast-music"],
        ..OPT
    });
    // Off from the start: the import renders m0372_0 at the GameCube's tempo (OPENING_TEMPO,
    // host/dreamcast.rs; docs/audio.md, "The opening's song").
    o.push(Opt {
        id: "gamecube_intro_music",
        deck: Deck::Sound,
        kind: Kind::Toggle,
        label: "GameCube music for the opening",
        help: "The new game's opening, Fina's flight and Alfonso's ship, is cut to the GameCube's \
               music, so the import plays the Dreamcast's song there at the GameCube's tempo. This \
               plays the GameCube's own song instead, for a soundtrack imported before 1.4.2 or if \
               you prefer it.",
        flag: Some("--gamecube-intro-music"),
        initial: "off",
        owners: &["--gamecube-intro-music"],
        needs: Some("dreamcast_music"),
        ..OPT
    });
    o.push(Opt {
        id: "voices",
        deck: Deck::Sound,
        kind: Kind::Choice,
        label: "Voices",
        help: "Who shouts the battle cries and speaks in the scenes: the English cast, or the \
               original Japanese cast from the Japanese disc (Setup). The text stays in its own \
               language.",
        choices: vec![
            choice("en", "English", ""),
            choice("ja", "Japanese", "--voices ja"),
        ],
        initial: "en",
        owners: &["--voices"],
        needs: Some("jp_disc"),
        ..OPT
    });
    // src/features/music/volume.c, docs/audio.md "Volume".
    o.push(Opt {
        id: "music_volume",
        deck: Deck::Sound,
        kind: Kind::Choice,
        label: "Music volume",
        help: "How loud the music is, the GameCube's or the Dreamcast soundtrack.",
        choices: vec![
            choice("100", "100%", ""),
            choice("90", "90%", "--music-volume 90"),
            choice("80", "80%", "--music-volume 80"),
            choice("70", "70%", "--music-volume 70"),
            choice("60", "60%", "--music-volume 60"),
            choice("50", "50%", "--music-volume 50"),
            choice("40", "40%", "--music-volume 40"),
            choice("30", "30%", "--music-volume 30"),
            choice("20", "20%", "--music-volume 20"),
            choice("10", "10%", "--music-volume 10"),
            choice("0", "Off", "--music-volume 0"),
        ],
        initial: "100",
        owners: &["--music-volume"],
        ..OPT
    });
    o.push(Opt {
        id: "effects_volume",
        deck: Deck::Sound,
        kind: Kind::Choice,
        label: "Sound and voice volume",
        help: "How loud everything but the music is: sound effects and voices. If the music is too quiet for \
               you, turn this down and your speakers up.",
        choices: vec![
            choice("100", "100%", ""),
            choice("90", "90%", "--effects-volume 90"),
            choice("80", "80%", "--effects-volume 80"),
            choice("70", "70%", "--effects-volume 70"),
            choice("60", "60%", "--effects-volume 60"),
            choice("50", "50%", "--effects-volume 50"),
            choice("40", "40%", "--effects-volume 40"),
            choice("30", "30%", "--effects-volume 30"),
            choice("20", "20%", "--effects-volume 20"),
            choice("10", "10%", "--effects-volume 10"),
            choice("0", "Off", "--effects-volume 0"),
        ],
        initial: "100",
        owners: &["--effects-volume"],
        ..OPT
    });
    o.push(Opt {
        id: "mute",
        deck: Deck::Sound,
        kind: Kind::Toggle,
        label: "Mute",
        help: "Silence on deck. Nothing plays at all.",
        flag: Some("--mute"),
        initial: "off",
        owners: &["--mute"],
        ..OPT
    });

    // Prototypes.
    o.push(Opt {
        id: "new_game_plus",
        deck: Deck::Prototypes,
        kind: Kind::Toggle,
        label: "New Game+",
        help: "A third line on the title starts the story over with the levels, gear, items and gold \
               of a save made in Soltis, at the story's end. Enemies are as strong as your party. \
               The crew, the ship and the story's own items start over too. It's a beta: tell us \
               on Discord how the fights feel.",
        flag: Some("--new-game-plus"),
        initial: "off",
        owners: &["--new-game-plus"],
        beta: true,
        ..OPT
    });
    o.push(Opt {
        id: "day_night",
        deck: Deck::Prototypes,
        kind: Kind::Choice,
        label: "Day and night",
        help: "The world map's sky, fog, clouds and light turn through dawn, day, dusk and night. \
               Looks only; battles and saves are untouched.",
        choices: vec![
            choice("off", "Off", ""),
            choice("12", "12-minute day", "--day-night=12"),
            choice("24", "24-minute day", "--day-night"),
            choice("48", "48-minute day", "--day-night=48"),
        ],
        initial: "off",
        owners: &["--day-night"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "ship_traffic",
        deck: Deck::Prototypes,
        kind: Kind::Choice,
        label: "Ship traffic",
        help: "More ships in the world map's sky: traders, patrols and convoys that sail between \
               ports and round them. Looks only: they can't be hailed or fought, and battles and \
               saves are untouched.",
        choices: vec![
            choice("off", "Off", ""),
            choice("light", "Light", "--ship-traffic=light"),
            choice("normal", "Normal", "--ship-traffic"),
            choice("busy", "Busy", "--ship-traffic=busy"),
        ],
        initial: "off",
        owners: &["--ship-traffic"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "real_clouds",
        deck: Deck::Prototypes,
        kind: Kind::Toggle,
        label: "Real clouds",
        help: "Clouds with depth in place of the painted sky: a sea of cloud below the ship and \
               towers of cumulus above, lit by the sun, that islands stand in front of and behind.",
        flag: Some("--real-clouds"),
        initial: "off",
        owners: &["--real-clouds"],
        prototype: true,
        demanding: true,
        ..OPT
    });
    o.push(Opt {
        id: "weather",
        deck: Deck::Prototypes,
        kind: Kind::Choice,
        label: "Weather",
        help: "Storms drift over the world map: dark towers of real cloud with lightning in them, and \
               rain on the deck when you sail under one. Looks only: no wind, and battles come as \
               they always do. Turns real clouds on. Has flashes of light.",
        choices: vec![
            choice("off", "Off", ""),
            choice("drift", "Passing storms", "--weather"),
            choice("rain", "Always rain", "--weather=rain"),
            choice("storm", "Always storm", "--weather=storm"),
            choice("snow", "Always snow", "--weather=snow"),
        ],
        initial: "off",
        owners: &["--weather"],
        prototype: true,
        demanding: true,
        ..OPT
    });
    // src/features/worldmap/storm_schedule.h, docs/weather.md "How often, and how hard".
    o.push(Opt {
        id: "storms",
        deck: Deck::Prototypes,
        kind: Kind::Choice,
        label: "How often storms come",
        help: "For Weather's passing storms, on foot and on the world map. Some bring light rain and a few are \
               downpours. Sometimes has half as much rain as Often, and Rarely a quarter.",
        choices: vec![
            choice("often", "Often", ""),
            choice("sometimes", "Sometimes", "--storms sometimes"),
            choice("rarely", "Rarely", "--storms rarely"),
        ],
        initial: "often",
        owners: &["--storms"],
        prototype: true,
        needs: Some("weather"),
        ..OPT
    });
    // Weather brings them unless this row says otherwise (`rocks`, src/features/options/options.c).
    o.push(Opt {
        id: "rocks",
        deck: Deck::Prototypes,
        kind: Kind::Choice,
        label: "Better rocks",
        help: "The world map's rock fields are thick with solid, craggy stones in place of flat \
               pictures of them. Sail through and they burst out of the ship's way, then drift \
               back behind it. Looks only: rocks that stopped your ship still do. With Weather has \
               them on whenever Weather is.",
        choices: vec![
            choice("weather", "With Weather", ""),
            choice("on", "On", "--rocks"),
            choice("off", "Off", "--no-rocks"),
        ],
        initial: "weather",
        owners: &["--rocks", "--no-rocks"],
        prototype: true,
        demanding: true,
        ..OPT
    });
    o.push(Opt {
        id: "god_rays",
        deck: Deck::Prototypes,
        kind: Kind::Choice,
        label: "Sun shafts",
        help: "A low sun behind the clouds, its light falling through the gaps in shafts.",
        choices: vec![
            choice("off", "Off", ""),
            choice("sun", "Sunlit", "--god-rays"),
            choice("storm", "Stormy", "--god-rays=storm"),
        ],
        initial: "off",
        owners: &["--god-rays"],
        prototype: true,
        demanding: true,
        ..OPT
    });
    // The dialogue log (src/features/dialogue/dialogue_log.cpp, docs/dialogue-log.md).
    o.push(Opt {
        id: "dialogue_log",
        deck: Deck::Prototypes,
        kind: Kind::Toggle,
        label: "Dialogue log",
        help: "Missed a line, or back after a while? Press Back (Select, View) or Backspace for what \
               was said before, with who said it. Each save keeps its own. Up and Down scroll, B \
               closes it.",
        flag: Some("--dialogue-log"),
        initial: "off",
        owners: &["--dialogue-log"],
        prototype: true,
        ..OPT
    });
    o.push(Opt {
        id: "lip_sync",
        deck: Deck::Prototypes,
        kind: Kind::Folder,
        label: "Lip sync",
        help: "Mouths open and close while a line types out, from a folder of painted open-mouth \
               faces (tools/textures/mouths.py).",
        flag: Some("--lip-sync"),
        initial: "",
        owners: &["--lip-sync"],
        prototype: true,
        ..OPT
    });

    // Mods.
    o.push(Opt {
        id: "scripts",
        deck: Deck::Mods,
        kind: Kind::Choice,
        label: "Enemy scripts in Lua",
        help: "Enemies think in Lua converted from your disc, which is what mods change. Off: the \
               disc's own programs, and no mods.",
        choices: vec![
            choice("on", "On", ""),
            choice("off", "Off", "--no-scripts"),
        ],
        initial: "on",
        owners: &["--no-scripts", "--scripts"],
        ..OPT
    });
    o.push(Opt {
        id: "scripts_folder",
        deck: Deck::Mods,
        kind: Kind::Folder,
        label: "Another scripts folder",
        help: "Plays the scripts and mods in this folder instead of the game's own.",
        flag: Some("--scripts"),
        initial: "",
        owners: &["--scripts", "--no-scripts"],
        needs: Some("scripts"),
        ..OPT
    });
    o.push(Opt {
        id: "files",
        deck: Deck::Mods,
        kind: Kind::Folder,
        label: "Loose files",
        help: "Plays with the files in this folder, laid out as the disc is, in place of the disc's.",
        flag: Some("--files"),
        initial: "",
        owners: &["--files"],
        ..OPT
    });
    o.push(Opt {
        id: "tables",
        deck: Deck::Mods,
        kind: Kind::Folder,
        label: "Data tables",
        help: "Items, weapons, spells and the rest as edited in this folder (--extract-tables writes \
               them).",
        flag: Some("--tables"),
        initial: "",
        owners: &["--tables"],
        ..OPT
    });
    o.push(Opt {
        id: "map_objects",
        deck: Deck::Mods,
        kind: Kind::Folder,
        label: "Map objects",
        help: "Each map's people, chests and doors as edited in this folder (--extract-maps writes \
               them).",
        flag: Some("--map-objects"),
        initial: "",
        owners: &["--map-objects"],
        ..OPT
    });

    // Controls: the touch controls (src/features/controls/touch_controls.cpp, docs/controls.md),
    // on Android, where a phone or a tablet may have no controller. Listed above the keys.
    if android {
        o.push(Opt {
            id: "touch_controls",
            deck: Deck::Controls,
            kind: Kind::Choice,
            label: "Touch controls",
            help: "A GameCube pad on the screen: the stick and the D-pad under your left thumb, A, B, X, \
                   Y and the C-stick under your right. Without a controller it shows from the start; pick \
                   one up and it gets out of the way, and a touch brings it back.",
            choices: vec![
                choice("auto", "When there's no controller", ""),
                choice("on", "Always", "--touch-controls on"),
                choice("off", "Never", "--touch-controls off"),
            ],
            initial: "auto",
            owners: &["--touch-controls"],
            ..OPT
        });
        o.push(Opt {
            id: "touch_style",
            deck: Deck::Controls,
            kind: Kind::Choice,
            label: "Face buttons",
            help: "The GameCube's own arrangement (a big A with B, X and Y round it), or a plain diamond \
                   like a Switch's or an Xbox's, with A at the bottom, B left, X right and Y on top.",
            choices: vec![
                choice("gamecube", "GameCube", ""),
                choice("diamond", "Diamond, like a Switch", "--touch-style diamond"),
            ],
            initial: "gamecube",
            owners: &["--touch-style"],
            ..OPT
        });
        o.push(Opt {
            id: "touch_size",
            deck: Deck::Controls,
            kind: Kind::Choice,
            label: "Touch controls' size",
            help: "Bigger buttons for big thumbs, smaller ones to see more of the sky.",
            choices: vec![
                choice("small", "Small", "--touch-size small"),
                choice("medium", "Medium", ""),
                choice("large", "Large", "--touch-size large"),
            ],
            initial: "medium",
            owners: &["--touch-size"],
            ..OPT
        });
        o.push(Opt {
            id: "touch_opacity",
            deck: Deck::Controls,
            kind: Kind::Choice,
            label: "Touch controls' strength",
            help: "How much the pad shows over the game.",
            choices: vec![
                choice("35", "Faint", "--touch-opacity 35"),
                choice("60", "Medium", ""),
                choice("85", "Bold", "--touch-opacity 85"),
            ],
            initial: "60",
            owners: &["--touch-opacity"],
            ..OPT
        });
    }

    // What's new.
    #[cfg(feature = "new-version")]
    if !android {
        o.push(Opt {
            id: NEW_VERSIONS,
            deck: Deck::News,
            kind: Kind::Toggle,
            label: "Look out for new versions",
            help: "As the launcher opens, it asks GitHub for the newest version's number and tells you here \
                   when yours is older. Nothing about you or your game is sent, though GitHub sees your \
                   internet address, as any website does. Off: the launcher never goes online.",
            initial: "on",
            ..OPT
        });
    }
    o
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The options of the pages in the game that change nothing until its next start. An option added
    /// to those pages has a row in the game's table, or its name here (docs/launcher.md, "In the game").
    #[test]
    fn what_waits_for_the_next_start() {
        let table = include_str!("../../features/options/options.c");
        let live = |flag: &&str| table.contains(&format!("\"{flag}\"}}")) || table.contains(&format!("\"{flag}\", \"--"));
        for (platform, android) in
            [(Platform::Mac, false), (Platform::Windows, false), (Platform::Linux, false), (Platform::Android, true)]
        {
            let options = make(platform, android, android);
            let waiting = options.iter().filter(|option| option.deck.in_game() && !option.owners.iter().any(|flag| live(&flag)));
            for option in waiting {
                assert!(matches!(option.id, "renderer" | "title_logo" | "voices" | "import_card" | "companion"), "{}", option.id);
            }
        }
    }
}
