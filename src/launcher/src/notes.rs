//! Release notes for What's new (docs/launcher.md, "What's new"): versions, and the bit of
//! Markdown the notes (CHANGELOG.md) are written in.

/// A version's numbers: "v1.2.3", "1.2" or git describe's "v1.1.0-22-g0f8e58b" (1.1.0, a build
/// after it). In order, by the numbers alone.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, PartialOrd, Ord)]
pub struct Version {
    pub major: u32,
    pub minor: u32,
    pub patch: u32,
}

impl std::fmt::Display for Version {
    fn fmt(&self, f: &mut std::fmt::Formatter) -> std::fmt::Result {
        write!(f, "{}.{}.{}", self.major, self.minor, self.patch)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum BlockKind {
    /// `## 1.2.0` (a version).
    Heading,
    /// `###` or `#`.
    Subheading,
    /// `-`, `*` or `+`, `indent` deep.
    Bullet,
    Paragraph,
    /// A blank line between blocks.
    Gap,
}

/// Release notes as the launcher shows them.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Block {
    pub kind: BlockKind,
    /// Without the Markdown: no `**` or backticks, links as their words, ASCII quotes and dashes.
    pub text: String,
    pub indent: usize,
}

/// One version's part of CHANGELOG.md: the "## <version>" line and what follows, up to the next.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Section {
    /// "1.2.0 (2026-12-14)".
    pub heading: String,
    pub version: Option<Version>,
    pub body: String,
}

fn trim(text: &str) -> &str {
    text.trim_matches([' ', '\t', '\r'])
}

/// The number at the start of `text`, and what follows it. It stops at 100,000, so a long run of
/// digits can't overflow.
fn read_number(text: &str) -> Option<(u32, &str)> {
    let mut value = 0;
    let mut length = 0;
    for digit in text.bytes().take_while(u8::is_ascii_digit) {
        if value >= 100_000 {
            break;
        }
        value = value * 10 + u32::from(digit - b'0');
        length += 1;
    }
    (length > 0).then(|| (value, &text[length..]))
}

/// The version at the start of `text`, and what follows it. One number alone is a version only
/// when nothing follows.
fn read_version(text: &str) -> Option<(Version, &str)> {
    let mut rest = text.strip_prefix(['v', 'V']).unwrap_or(text);
    let mut parts = [0; 3];
    let mut count = 0;
    while let Some((number, after)) = read_number(rest) {
        parts[count] = number;
        count += 1;
        rest = after;
        match after.strip_prefix('.') {
            Some(next) if count < 3 && next.starts_with(|c: char| c.is_ascii_digit()) => rest = next,
            _ => break,
        }
    }
    let [major, minor, patch] = parts;
    (count >= 2 || (count == 1 && rest.is_empty())).then_some((Version { major, minor, patch }, rest))
}

/// `None` for anything that isn't a version ("dev", "rehearsal", a bare commit).
pub fn parse_version(text: &str) -> Option<Version> {
    read_version(trim(text)).map(|(version, _)| version)
}

/// Whether `text` is a release's own version ("v1.2.0", "1.2"): no commits after the tag, no
/// -dirty. A build between releases is not one.
pub fn is_release(text: &str) -> bool {
    read_version(text).is_some_and(|(_, rest)| rest.is_empty())
}

/// A release's own version, as `is_release` has it, from someone else's text: numbers past 9999 are not
/// taken for one.
#[cfg(feature = "new-version")]
pub fn parse_release(text: &str) -> Option<Version> {
    let (version, rest) = read_version(text)?;
    let Version { major, minor, patch } = version;
    (rest.is_empty() && [major, minor, patch].iter().all(|number| *number <= 9999)).then_some(version)
}

/// The notes are drawn in fonts that carry Latin-1 only: typographic quotes, dashes and the like
/// become their ASCII stand-ins; other characters past Latin-1 are dropped.
fn push_plain(out: &mut String, c: char) {
    match c {
        '\u{2018}' | '\u{2019}' | '\u{2032}' => out.push('\''),
        '\u{201C}' | '\u{201D}' | '\u{2033}' => out.push('"'),
        '\u{2013}' | '\u{2014}' | '\u{2212}' | '\u{2022}' => out.push('-'),
        '\u{2026}' => out.push_str("..."),
        '\u{00A0}' | '\u{2009}' | '\u{202F}' => out.push(' '),
        '\u{2192}' => out.push_str("->"),
        '\0'..='\u{FF}' => out.push(c),
        _ => {}
    }
}

/// `[words](link)` at the start of `text`: the words, and what follows the link.
fn read_link(text: &str) -> Option<(&str, &str)> {
    let (words, rest) = text.strip_prefix('[')?.split_once(']')?;
    let (_, rest) = rest.strip_prefix('(')?.split_once(')')?;
    Some((words, rest))
}

/// A line without its inline Markdown: `**bold**`, `__bold__`, `` `code` ``, `[words](link)` as
/// words; images and HTML comments dropped.
fn inline_text(line: &str) -> String {
    let mut out = String::new();
    let mut rest = line;
    while let Some(c) = rest.chars().next() {
        if let Some(comment) = rest.strip_prefix("<!--") {
            rest = comment.split_once("-->").map_or("", |(_, after)| after);
        } else if rest.starts_with("**") || rest.starts_with("__") {
            rest = &rest[2..];
        } else if c == '`' {
            rest = &rest[1..];
        } else if let Some((words, after)) = read_link(rest) {
            words.chars().for_each(|c| push_plain(&mut out, c));
            rest = after;
        } else if let Some((_, after)) = rest.strip_prefix('!').and_then(read_link) {
            rest = after;
        } else {
            push_plain(&mut out, c);
            rest = &rest[c.len_utf8()..];
        }
    }
    out
}

pub fn parse_notes(markdown: &str) -> Vec<Block> {
    let mut blocks: Vec<Block> = Vec::new();
    let mut in_comment = false;
    let mut in_code = false;
    for raw in markdown.split('\n') {
        let mut raw = raw.strip_suffix('\r').unwrap_or(raw);
        // A comment that runs over lines, and fenced code, are left out.
        if in_comment {
            let Some((_, after)) = raw.split_once("-->") else {
                continue;
            };
            raw = after;
            in_comment = false;
        }
        if let Some(open) = raw.find("<!--") {
            if !raw[open..].contains("-->") {
                raw = &raw[..open];
                in_comment = true;
            }
        }
        let line = trim(raw);
        if line.starts_with("```") {
            in_code = !in_code;
            continue;
        }
        if in_code || line == "---" || line == "***" {
            continue;
        }
        let mut add = |kind, text: &str, indent| blocks.push(Block { kind, text: inline_text(trim(text)), indent });
        if let Some(heading) = line.strip_prefix("## ") {
            add(BlockKind::Heading, heading, 0);
        } else if line.starts_with('#') {
            add(BlockKind::Subheading, line.trim_start_matches('#'), 0);
        } else if let Some(bullet) = line.strip_prefix(['-', '*', '+']).and_then(|rest| rest.strip_prefix(' ')) {
            let lead = raw.len() - raw.trim_start_matches([' ', '\t']).len();
            add(BlockKind::Bullet, bullet, lead.min(8) / 2);
        } else {
            match blocks.last_mut() {
                Some(last) if line.is_empty() => {
                    if last.kind != BlockKind::Gap {
                        blocks.push(Block { kind: BlockKind::Gap, text: String::new(), indent: 0 });
                    }
                }
                None if line.is_empty() => {}
                // A wrapped line continues the bullet or paragraph above it.
                Some(last) if matches!(last.kind, BlockKind::Bullet | BlockKind::Paragraph) => {
                    last.text.push(' ');
                    last.text.push_str(&inline_text(line));
                }
                _ => blocks.push(Block { kind: BlockKind::Paragraph, text: inline_text(line), indent: 0 }),
            }
        }
    }
    while blocks.last().is_some_and(|last| last.kind == BlockKind::Gap) {
        blocks.pop();
    }
    blocks
}

pub fn changelog_sections(markdown: &str) -> Vec<Section> {
    let mut sections: Vec<Section> = Vec::new();
    for line in markdown.split_terminator('\n') {
        if let Some(heading) = line.strip_prefix("## ").map(trim) {
            sections.push(Section {
                heading: heading.into(),
                version: parse_version(heading),
                body: String::new(),
            });
        } else if let Some(current) = sections.last_mut() {
            current.body.push_str(line);
            current.body.push('\n');
        }
    }
    sections
}
