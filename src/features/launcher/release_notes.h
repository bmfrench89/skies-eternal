/*
 * Release notes for the launcher's What's new deck (docs/launcher.md, "What's new"): this
 * build's version and its notes (CHANGELOG.md, compiled in). Nothing here draws or touches
 * SDL, so the preview tool builds it as is. The launcher never goes online: new versions
 * are announced on the website and the Discord.
 */
#pragma once

#include <string>
#include <vector>

namespace skies::launcher {

/* A version's numbers: "v1.2.3", "1.2" or git describe's "v1.1.0-22-g0f8e58b" (1.1.0, a
 * build after it). Anything else ("dev", "rehearsal", a bare commit) is not valid. */
struct Version {
  int major = 0, minor = 0, patch = 0;
  bool valid = false;
};

Version parse_version(const std::string &text);

/* <0, 0 or >0, as a is older than, the same as or newer than b (by the numbers alone). */
int compare(const Version &a, const Version &b);

/* Whether `text` is a release's own version ("v1.2.0", "1.2"): no commits after the tag,
 * no -dirty. A build between releases is not one. */
bool is_release(const std::string &text);

/* Release notes as the launcher shows them: a little Markdown, read a line at a time. */
struct NoteBlock {
  enum class Kind {
    Heading,    /* ## 1.2.0 (a version) */
    Subheading, /* ### or # */
    Bullet,     /* - or *, `indent` deep */
    Paragraph,
    Gap,        /* a blank line between blocks */
  };
  Kind kind;
  std::string text; /* without the Markdown: no **, `, links as their words, ASCII quotes and dashes */
  int indent = 0;
};

std::vector<NoteBlock> parse_notes(const std::string &markdown);

/* One version's part of CHANGELOG.md: the "## <version>" heading's line and what follows
 * up to the next such heading. */
struct NoteSection {
  std::string heading; /* "1.2.0 (2026-12-14)" */
  Version version;
  std::string body;
};

std::vector<NoteSection> changelog_sections(const std::string &markdown);

} // namespace skies::launcher
