//! Which options count, which keep others off, and the command line they make.

use crate::mods::Language;
use crate::options::{self, Choice, Kind, Opt, Platform};
use crate::settings::{BaseArgs, Settings};

/// Where the launcher runs.
#[derive(Clone, Copy, Debug)]
pub struct Config {
    pub platform: Platform,
    /// Android's launcher: its touch controls, and Fewer draws on and urged, because its
    /// handhelds' tile-based GPUs pay for every draw in each bin (docs/fps.md). True on Android;
    /// the preview tool sets it to draw that launcher on a desktop.
    pub android: bool,
    /// Android or a Steam Deck (`skies_handheld`, src/host/handheld.c), whose screen is wide, is
    /// the whole window and is held close: widescreen starts on, and the launcher is laid out
    /// bigger with a scrollbar a finger can hold.
    pub handheld: bool,
}

pub struct Launcher {
    pub config: Config,
    /// Whether the chosen disc is the European one (GEAP8P), which holds French, German and
    /// Spanish itself (decision 0047), so they need no European disc beside it.
    pub disc_european: bool,
    options: Vec<Opt>,
}

/// A tag beside an option's name.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Advice {
    pub text: &'static str,
    pub warning: bool,
}

/// One clash between an option and another: the value of each that clashes (`None`: on at all).
struct Clash<'a> {
    other: &'a Opt,
    other_value: Option<&'static str>,
    my_value: Option<&'static str>,
    /// "!id": the option does nothing while the other is on, so it always gives way.
    yields: bool,
}

/// "id" or "id=value", split.
fn clash_parts(entry: &'static str) -> (&'static str, Option<&'static str>) {
    match entry.split_once('=') {
        Some((id, value)) => (id, Some(value)),
        None => (entry, None),
    }
}

/// Whether the command line decides this option (it names one of its owners).
pub fn locked(option: &Opt, base: &BaseArgs) -> bool {
    option.owners.iter().any(|owner| base.has(owner))
}

/// Whether the command line holds a choice's flags: "--msaa 4" (the flag and its value) or
/// "--cel-shade=lines" (in one), or a bare "--bloom" given alone.
fn base_holds(base: &BaseArgs, args: &'static str) -> bool {
    let mut tokens = args.split_whitespace();
    let Some(first) = tokens.next() else {
        return false;
    };
    let (flag, value) = match first.split_once('=') {
        Some((flag, value)) => (flag, value),
        None => (first, tokens.next().unwrap_or("")),
    };
    if !base.has(flag) {
        return false;
    }
    let given = base.value(flag);
    if value.is_empty() {
        given.is_empty() || given.starts_with(b"--")
    } else {
        given == value.as_bytes()
    }
}

/// Whether the command line holds the flag of "--flag=value" with no value of its own.
fn bare_flag_given(base: &BaseArgs, args: &'static str) -> bool {
    let first = args.split_whitespace().next().and_then(|first| first.split_once('='));
    first.is_some_and(|(flag, _)| base_holds(base, flag))
}

/// The option's value as the command line decides it, for one that is locked: the choice whose
/// flags it holds (else the initial), or a toggle's on or off.
fn locked_value<'a>(option: &Opt, base: &'a BaseArgs) -> &'a [u8] {
    match option.kind {
        Kind::Toggle if option.flag.is_some_and(|flag| base.has(flag)) => b"on",
        Kind::Toggle => b"off",
        Kind::Choice => option
            .choices
            .iter()
            .find(|choice| base_holds(base, choice.args))
            // A bare flag no choice has as its own ("--bloom") is the first look it can have.
            .or_else(|| option.choices.iter().find(|choice| bare_flag_given(base, choice.args)))
            .map_or(option.initial, |choice| choice.value)
            .as_bytes(),
        Kind::File | Kind::Folder => option.flag.map_or(&[], |flag| base.value(flag)),
    }
}

/// Whether a path option is in use: it has a path and its ".use" switch is not off.
fn path_used(settings: &Settings, option: &Opt) -> bool {
    let switch = settings.values.get(format!("{}.use", option.id).as_bytes());
    !value_of(settings, option).is_empty() && switch.is_none_or(|value| value != b"off")
}

/// Whether an option counts as on, for another's `needs`.
fn counts(settings: &Settings, option: &Opt) -> bool {
    let value = value_of(settings, option);
    match option.kind {
        Kind::Toggle => value == b"on",
        Kind::Choice => {
            value == b"on"
                || value != b"off" // which may have a flag of its own (--no-scripts)
                    && option.choices.iter().any(|choice| choice.value.as_bytes() == value && !choice.args.is_empty())
        }
        Kind::File | Kind::Folder => path_used(settings, option),
    }
}

/// The option's saved value, or its initial one.
fn value_of<'a>(settings: &'a Settings, option: &Opt) -> &'a [u8] {
    settings.values.get(option.id.as_bytes()).map_or(option.initial.as_bytes(), |value| value)
}

impl Launcher {
    pub fn new(config: Config) -> Launcher {
        let options = options::make(config.platform, config.android, config.handheld);
        Launcher { config, disc_european: false, options }
    }

    /// Puts the scripts folder's language mods in the Text language row, after the port's own
    /// languages. A mod with one of their codes is left out, as the game would play its own.
    pub fn set_languages(&mut self, languages: &[Language]) {
        let Some(row) = self.options.iter_mut().find(|option| option.id == "language") else { return };
        row.choices.retain(|choice| !choice.from_mod);
        for language in languages {
            if row.choices.iter().all(|choice| choice.value != language.code) {
                row.choices.push(Choice::language(&language.code, &language.name));
            }
        }
    }

    /// Every option, in the order the decks list them.
    pub fn options(&self) -> &[Opt] {
        &self.options
    }

    pub fn find(&self, id: &str) -> Option<&Opt> {
        self.options.iter().find(|option| option.id == id)
    }

    /// A setting's value: what was saved, an option's initial one, or nothing.
    pub fn get<'a>(&self, settings: &'a Settings, id: &str) -> &'a [u8] {
        match self.find(id) {
            Some(option) => value_of(settings, option),
            None => settings.values.get(id.as_bytes()).map_or(&[], |value| value),
        }
    }

    /// Whether the option this one `needs` is on (always, for one that needs nothing).
    pub fn needs_met(&self, option: &Opt, settings: &Settings, base: &BaseArgs) -> bool {
        match option.needs {
            None => true,
            Some(id) => self.find(id).is_some_and(|need| !locked(need, base) && counts(settings, need)),
        }
    }

    /// Whether a choice can be made: what it `needs` is set (a choice that needs the European
    /// disc also can when the disc itself is European). One that can't is shown greyed, and the
    /// option makes no flag while it is the saved one.
    pub fn choice_met(&self, choice: &Choice, settings: &Settings, base: &BaseArgs) -> bool {
        match choice.needs {
            None => true,
            Some("eu_disc") if self.disc_european => true,
            Some(id) => self.find(id).is_some_and(|need| locked(need, base) || counts(settings, need)),
        }
    }

    /// Whether an option is on for a clash, as saved or as the command line decides it (not as
    /// other clashes leave it, so the rules below never go round in a circle): on at all, or set
    /// to `value`.
    fn clash_on(&self, option: &Opt, value: Option<&str>, settings: &Settings, base: &BaseArgs) -> bool {
        if locked(option, base) {
            let now = locked_value(option, base);
            return match value {
                Some(value) => now == value.as_bytes(),
                None => now != option.initial.as_bytes() && now != b"off" && !now.is_empty(),
            };
        }
        if !self.needs_met(option, settings, base) {
            return false;
        }
        match value {
            Some(value) => value_of(settings, option) == value.as_bytes(),
            None => counts(settings, option),
        }
    }

    /// Whether a demanding option is on, so its row warns (`options::DEMANDING`).
    pub fn strains(&self, option: &Opt, settings: &Settings, base: &BaseArgs) -> bool {
        option.demanding && self.clash_on(option, None, settings, base)
    }

    /// The option's clashes: the ones it lists, then the ones that list it.
    fn clashes_of(&self, option: &Opt) -> Vec<Clash<'_>> {
        let mut out = Vec::new();
        for entry in option.clashes {
            let one_way = entry.strip_prefix('!');
            let (id, other_value) = clash_parts(one_way.unwrap_or(entry));
            if let Some(other) = self.find(id) {
                out.push(Clash { other, other_value, my_value: None, yields: one_way.is_some() });
            }
        }
        for other in &self.options {
            // One way ("!id"), the other gives way and this one never does.
            for entry in other.clashes.iter().filter(|entry| !entry.starts_with('!')) {
                let (id, my_value) = clash_parts(entry);
                if id == option.id {
                    out.push(Clash { other, other_value: None, my_value, yields: false });
                }
            }
        }
        out
    }

    /// Whether a clash with an option the command line turns on keeps `option` off (so it is off
    /// for its own clashes too).
    fn yields_to_command_line(&self, option: &Opt, settings: &Settings, base: &BaseArgs) -> bool {
        !locked(option, base)
            && self.clashes_of(option).iter().any(|clash| {
                locked(clash.other, base)
                    && self.clash_on(clash.other, clash.other_value, settings, base)
                    && self.clash_on(option, clash.my_value, settings, base)
            })
    }

    /// Whether `other` is listed before `option`.
    fn listed_first(&self, other: &Opt, option: &Opt) -> bool {
        let place = |wanted: &Opt| self.options.iter().position(|option| option.id == wanted.id);
        place(other) < place(option)
    }

    /// Whether the clash keeps `option` from being used: the other is on, and either this one
    /// isn't or the other is listed first (when both are on the first wins, so the player can
    /// always turn it off and free the other). One the command line decides is never kept from
    /// it, and beats one it doesn't.
    fn clash_blocks(&self, option: &Opt, clash: &Clash, settings: &Settings, base: &BaseArgs) -> bool {
        if locked(option, base) || !self.clash_on(clash.other, clash.other_value, settings, base) {
            return false;
        }
        if locked(clash.other, base) {
            return true;
        }
        if self.yields_to_command_line(clash.other, settings, base) {
            return false;
        }
        clash.yields
            || !self.clash_on(option, clash.my_value, settings, base)
            || self.listed_first(clash.other, option)
    }

    /// The option that keeps this one from being used: one it clashes with (`Opt::clashes`,
    /// either side naming the other) that is on. When both are on, the one listed first wins, so
    /// the player can always turn the winner off and free the other.
    pub fn blocker(&self, option: &Opt, settings: &Settings, base: &BaseArgs) -> Option<&Opt> {
        self.clashes_of(option)
            .iter()
            .find(|clash| clash.my_value.is_none() && self.clash_blocks(option, clash, settings, base))
            .map(|clash| clash.other)
    }

    /// The same for one of a choice option's choices, where the clash names that value
    /// ("cel_shade=lines": while MSAA is on, Ink only is greyed but Bands only is not). A saved
    /// choice that is blocked counts as the initial (`effective`).
    pub fn choice_blocker(
        &self,
        option: &Opt,
        choice: &Choice,
        settings: &Settings,
        base: &BaseArgs,
    ) -> Option<&Opt> {
        self.clashes_of(option)
            .iter()
            .find(|clash| clash.my_value == Some(choice.value) && self.clash_blocks(option, clash, settings, base))
            .map(|clash| clash.other)
    }

    /// The option's value as it counts: a saved choice that can't be made (or is blocked) counts
    /// as the initial.
    pub fn effective<'a>(&self, option: &Opt, settings: &'a Settings, base: &BaseArgs) -> &'a [u8] {
        let value = value_of(settings, option);
        let kept_off = option.choices.iter().any(|choice| {
            choice.value.as_bytes() == value
                && (!self.choice_met(choice, settings, base)
                    || self.choice_blocker(option, choice, settings, base).is_some())
        });
        // A language whose mod is gone: English, as the game plays it.
        let gone = option.id == "language" && option.choices.iter().all(|choice| choice.value.as_bytes() != value);
        if kept_off || gone {
            option.initial.as_bytes()
        } else {
            value
        }
    }

    /// A word of advice shown as a tag beside an option's name. On Android, where Fewer draws
    /// starts on, it is marked recommended once turned off, and Smooth motion above 30 with Fewer
    /// draws off asks for it: without it a busy scene can't keep up, and the game slows and its
    /// sound crackles (docs/fps.md, docs/android.md).
    pub fn advice(&self, option: &Opt, settings: &Settings, base: &BaseArgs) -> Option<Advice> {
        let merge = self.find("merge_draws")?;
        // An option the command line decides is left to it.
        if !self.config.android
            || locked(merge, base)
            || locked(option, base)
            || self.effective(merge, settings, base) == b"on"
        {
            return None;
        }
        match option.id {
            "merge_draws" => Some(Advice { text: "recommended on Android", warning: false }),
            "fps" if self.effective(option, settings, base) != option.initial.as_bytes() => {
                Some(Advice { text: "turn on Fewer draws, below", warning: true })
            }
            _ => None,
        }
    }

    /// The flags the settings add to the command line (none for an option the command line
    /// decides, nor for one whose `needs` is off or that another blocks).
    pub fn settings_args(&self, settings: &Settings, base: &BaseArgs) -> Vec<Vec<u8>> {
        let mut out: Vec<Vec<u8>> = Vec::new();
        for option in &self.options {
            if locked(option, base)
                || !self.needs_met(option, settings, base)
                || self.blocker(option, settings, base).is_some()
            {
                continue;
            }
            let value = self.effective(option, settings, base);
            let first = out.len();
            match option.kind {
                Kind::Toggle => {
                    let flag = match value {
                        b"on" => option.flag,
                        b"off" => option.off_flag,
                        _ => None,
                    };
                    out.extend(flag.map(Into::into));
                }
                Kind::Choice => {
                    if let Some(choice) = option.choices.iter().find(|choice| choice.value.as_bytes() == value) {
                        out.extend(choice.args.split_whitespace().map(Into::into));
                    }
                }
                Kind::File | Kind::Folder => {
                    if let Some(flag) = option.flag.filter(|_| path_used(settings, option)) {
                        out.push(flag.into());
                        out.push(value.into());
                    }
                }
            }
            // --fps-lead is --fps with the pictures ahead of the tick: the same count.
            if option.id == "fps" && out.len() > first && self.get(settings, "fps_lead") == b"on" {
                out[first] = b"--fps-lead".to_vec();
            }
        }
        out
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn launcher() -> Launcher {
        Launcher::new(Config { platform: Platform::Mac, android: false, handheld: false })
    }

    /// The bloom the launcher shows for a command line that decides it.
    fn bloom_given(arg: &str) -> Vec<u8> {
        let launcher = launcher();
        let base = BaseArgs { args: vec![arg.into()] };
        locked_value(launcher.find("bloom").unwrap(), &base).to_vec()
    }

    /// Live battles left the launcher after 2.0.3 (docs/live-battles.md).
    #[test]
    fn a_saved_live_battles_does_nothing() {
        let (launcher, base) = (launcher(), BaseArgs::default());
        let mut settings = Settings::default();
        let without = launcher.settings_args(&settings, &base);
        settings.read(b"live_battles = on\n");
        assert_eq!(launcher.settings_args(&settings, &base), without);
    }

    #[test]
    fn auto_dialogue_is_opt_in_and_respects_the_command_line() {
        let (launcher, base) = (launcher(), BaseArgs::default());
        let mut settings = Settings::default();
        let flag = b"--auto-dialogue";
        let without = launcher.settings_args(&settings, &base);
        assert!(!without.iter().any(|arg| arg == flag));
        for speed in ["slow", "normal", "fast", "fixed"] {
            settings.set("auto_dialogue", speed);
            let args = launcher.settings_args(&settings, &base);
            assert!(args.windows(2).any(|pair| pair[0] == flag && pair[1] == speed.as_bytes()));
        }
        let forced = BaseArgs { args: vec![flag.to_vec(), b"normal".to_vec()] };
        assert_eq!(launcher.settings_args(&settings, &forced), without);
        assert_eq!(locked_value(launcher.find("auto_dialogue").unwrap(), &forced), b"normal");
        let forced_off = BaseArgs { args: vec![flag.to_vec(), b"off".to_vec()] };
        assert_eq!(launcher.settings_args(&settings, &forced_off), without);
        assert_eq!(locked_value(launcher.find("auto_dialogue").unwrap(), &forced_off), b"off");
        settings.set("auto_dialogue", "off");
        assert_eq!(launcher.settings_args(&settings, &base), without);
    }

    #[test]
    fn a_language_mod_is_a_text_language() {
        let mut launcher = launcher();
        let language = |code: &str, name: &str| Language { code: code.into(), name: name.into() };
        let mut settings = Settings::default();
        settings.read(b"language = ca\n");
        let base = BaseArgs::default();
        let given = |launcher: &Launcher, settings: &Settings| launcher.settings_args(settings, &base);
        assert!(!given(&launcher, &settings).contains(&b"--language".to_vec()));
        let row = launcher.find("language").unwrap();
        let own = row.choices.len();
        assert_eq!(launcher.effective(row, &settings, &base), row.initial.as_bytes());

        launcher.set_languages(&[language("ca", "Català"), language("fr", "Not the game's")]);
        assert_eq!(launcher.find("language").unwrap().choices.len(), own + 1);
        let args = given(&launcher, &settings);
        let at = args.iter().position(|arg| arg == b"--language").unwrap();
        assert_eq!(args[at + 1], b"ca");
        // It is in the scripts folder, which --no-scripts turns off.
        settings.read(b"scripts = off\n");
        assert!(!given(&launcher, &settings).contains(&b"--language".to_vec()));
        // Another folder has others.
        launcher.set_languages(&[]);
        assert_eq!(launcher.find("language").unwrap().choices.len(), own);
    }

    #[test]
    fn a_demanding_look_warns_while_it_is_on() {
        let launcher = launcher();
        let strains = |id: &str, saved: &str, given: &[&str]| {
            let mut settings = Settings::default();
            settings.read(saved.as_bytes());
            let base = BaseArgs { args: given.iter().map(|&arg| arg.into()).collect() };
            launcher.strains(launcher.find(id).unwrap(), &settings, &base)
        };
        for id in ["real_clouds", "weather", "rocks", "god_rays"] {
            assert!(!strains(id, "", &[]), "{id}");
        }
        assert!(strains("real_clouds", "real_clouds = on\n", &[]));
        assert!(strains("weather", "weather = drift\n", &[]));
        assert!(strains("rocks", "rocks = on\n", &[]));
        assert!(!strains("rocks", "rocks = off\n", &[]));
        assert!(strains("god_rays", "", &["--god-rays"]));
        assert!(!strains("bloom", "bloom = subtle\n", &[]));
    }

    #[test]
    fn a_saved_glowing_is_subtle() {
        let mut settings = Settings::default();
        settings.read(b"bloom = on\n");
        let args = launcher().settings_args(&settings, &BaseArgs::default());
        assert!(args.contains(&b"--bloom=subtle".to_vec()));
    }

    #[test]
    fn a_bare_bloom_shows_as_subtle() {
        assert_eq!(bloom_given("--bloom"), b"subtle");
        assert_eq!(bloom_given("--bloom=dreamy"), b"dreamy");
    }
}
