/*
 * Release notes for the What's new deck (release_notes.h): versions, and the bit of
 * Markdown the notes are written in.
 */

#include "release_notes.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>

namespace skies::launcher {

namespace {

/* Reads leading digits at `*at`; -1 when there are none. */
int read_number(const std::string &text, size_t *at) {
  size_t i = *at;
  int value = 0;
  bool any = false;
  while (i < text.size() && std::isdigit((unsigned char)text[i]) && value < 100000) {
    value = value * 10 + (text[i] - '0');
    ++i;
    any = true;
  }
  if (!any) {
    return -1;
  }
  *at = i;
  return value;
}

/* The numbers at the start of a version, and where they end. */
Version read_version(const std::string &text, size_t *end) {
  Version v;
  size_t i = 0;
  if (i < text.size() && (text[i] == 'v' || text[i] == 'V')) {
    ++i;
  }
  int parts[3] = {0, 0, 0};
  int count = 0;
  while (count < 3) {
    int n = read_number(text, &i);
    if (n < 0) {
      break;
    }
    parts[count++] = n;
    if (count < 3 && i + 1 < text.size() && text[i] == '.' && std::isdigit((unsigned char)text[i + 1])) {
      ++i;
    } else {
      break;
    }
  }
  if (count >= 2 || (count == 1 && i == text.size())) {
    v = {parts[0], parts[1], parts[2], true};
  }
  *end = i;
  return v;
}

/* ---- Markdown, as plain lines -------------------------------------------------------- */

/* The notes are drawn in fonts that carry Latin-1 only: typographic quotes, dashes and the
 * like become their ASCII stand-ins; other characters past Latin-1 are dropped. */
std::string plain(const std::string &in) {
  std::string out;
  for (size_t i = 0; i < in.size();) {
    unsigned char c = (unsigned char)in[i];
    if (c < 0x80) {
      out.push_back((char)c);
      ++i;
      continue;
    }
    uint32_t cp = 0;
    int length = 0;
    if ((c & 0xE0) == 0xC0) {
      cp = c & 0x1F;
      length = 2;
    } else if ((c & 0xF0) == 0xE0) {
      cp = c & 0x0F;
      length = 3;
    } else if ((c & 0xF8) == 0xF0) {
      cp = c & 0x07;
      length = 4;
    } else {
      ++i;
      continue;
    }
    if (i + length > in.size()) {
      break;
    }
    for (int k = 1; k < length; ++k) {
      cp = (cp << 6) | ((unsigned char)in[i + k] & 0x3F);
    }
    switch (cp) {
    case 0x2018: case 0x2019: case 0x2032: out += "'"; break;
    case 0x201C: case 0x201D: case 0x2033: out += "\""; break;
    case 0x2013: case 0x2014: case 0x2212: out += "-"; break;
    case 0x2026: out += "..."; break;
    case 0x2022: out += "-"; break;
    case 0x00A0: case 0x2009: case 0x202F: out += " "; break;
    case 0x2192: out += "->"; break;
    default:
      if (cp < 0x100) {
        out.append(in, i, length); /* Latin-1: the fonts have it */
      }
      break;
    }
    i += length;
  }
  return out;
}

/* A line's inline Markdown taken out: **bold**, __bold__, `code`, [words](link) as words,
 * images and HTML comments dropped. */
std::string inline_text(const std::string &line) {
  std::string out;
  for (size_t i = 0; i < line.size();) {
    if (line.compare(i, 4, "<!--") == 0) {
      size_t end = line.find("-->", i + 4);
      i = end == std::string::npos ? line.size() : end + 3;
      continue;
    }
    if (line.compare(i, 2, "**") == 0 || line.compare(i, 2, "__") == 0) {
      i += 2;
      continue;
    }
    if (line[i] == '`') {
      ++i;
      continue;
    }
    bool image = line[i] == '!' && i + 1 < line.size() && line[i + 1] == '[';
    if (line[i] == '[' || image) {
      size_t open = image ? i + 1 : i;
      size_t close = line.find(']', open);
      if (close != std::string::npos && close + 1 < line.size() && line[close + 1] == '(') {
        size_t end = line.find(')', close + 2);
        if (end != std::string::npos) {
          if (!image) {
            out += line.substr(open + 1, close - open - 1);
          }
          i = end + 1;
          continue;
        }
      }
    }
    out.push_back(line[i++]);
  }
  return plain(out);
}

std::string trim(const std::string &s) {
  size_t a = s.find_first_not_of(" \t\r");
  if (a == std::string::npos) {
    return "";
  }
  size_t b = s.find_last_not_of(" \t\r");
  return s.substr(a, b - a + 1);
}

} // namespace

Version parse_version(const std::string &text) {
  size_t end = 0;
  return read_version(trim(text), &end);
}

int compare(const Version &a, const Version &b) {
  if (a.major != b.major) {
    return a.major < b.major ? -1 : 1;
  }
  if (a.minor != b.minor) {
    return a.minor < b.minor ? -1 : 1;
  }
  if (a.patch != b.patch) {
    return a.patch < b.patch ? -1 : 1;
  }
  return 0;
}

bool is_release(const std::string &text) {
  size_t end = 0;
  Version v = read_version(text, &end);
  return v.valid && end == text.size();
}

std::vector<NoteBlock> parse_notes(const std::string &markdown) {
  std::vector<NoteBlock> blocks;
  bool in_comment = false;
  bool in_code = false;
  size_t start = 0;
  while (start <= markdown.size()) {
    size_t end = markdown.find('\n', start);
    if (end == std::string::npos) {
      end = markdown.size();
    }
    std::string raw = markdown.substr(start, end - start);
    start = end + 1;
    if (!raw.empty() && raw.back() == '\r') {
      raw.pop_back();
    }
    /* A comment that runs over lines, and fenced code, are left out. */
    if (in_comment) {
      size_t close = raw.find("-->");
      if (close == std::string::npos) {
        continue;
      }
      raw = raw.substr(close + 3);
      in_comment = false;
    }
    size_t open = raw.find("<!--");
    if (open != std::string::npos && raw.find("-->", open) == std::string::npos) {
      raw = raw.substr(0, open);
      in_comment = true;
    }
    std::string line = trim(raw);
    if (line.compare(0, 3, "```") == 0) {
      in_code = !in_code;
      continue;
    }
    if (in_code) {
      continue;
    }
    if (line.empty()) {
      if (!blocks.empty() && blocks.back().kind != NoteBlock::Kind::Gap) {
        blocks.push_back({NoteBlock::Kind::Gap, "", 0});
      }
      continue;
    }
    if (line == "---" || line == "***") {
      continue;
    }
    size_t lead = raw.find_first_not_of(" \t");
    int indent = (int)std::min<size_t>(lead == std::string::npos ? 0 : lead, 8) / 2;
    if (line.compare(0, 3, "## ") == 0) {
      blocks.push_back({NoteBlock::Kind::Heading, inline_text(trim(line.substr(3))), 0});
    } else if (line[0] == '#') {
      size_t hashes = line.find_first_not_of('#');
      blocks.push_back({NoteBlock::Kind::Subheading,
                        inline_text(trim(hashes == std::string::npos ? "" : line.substr(hashes))), 0});
    } else if ((line[0] == '-' || line[0] == '*' || line[0] == '+') && line.size() > 1 && line[1] == ' ') {
      blocks.push_back({NoteBlock::Kind::Bullet, inline_text(trim(line.substr(2))), indent});
    } else if (!blocks.empty() && (blocks.back().kind == NoteBlock::Kind::Bullet ||
                                   blocks.back().kind == NoteBlock::Kind::Paragraph)) {
      /* A wrapped line continues the bullet or paragraph above it. */
      blocks.back().text += " " + inline_text(line);
    } else {
      blocks.push_back({NoteBlock::Kind::Paragraph, inline_text(line), 0});
    }
  }
  while (!blocks.empty() && blocks.back().kind == NoteBlock::Kind::Gap) {
    blocks.pop_back();
  }
  return blocks;
}

std::vector<NoteSection> changelog_sections(const std::string &markdown) {
  std::vector<NoteSection> sections;
  size_t start = 0;
  NoteSection *current = nullptr;
  while (start < markdown.size()) {
    size_t end = markdown.find('\n', start);
    if (end == std::string::npos) {
      end = markdown.size();
    }
    std::string line = markdown.substr(start, end - start);
    start = end + 1;
    if (line.compare(0, 3, "## ") == 0) {
      std::string heading = trim(line.substr(3));
      sections.push_back({heading, parse_version(heading), ""});
      current = &sections.back();
      continue;
    }
    if (current != nullptr) {
      current->body += line + "\n";
    }
  }
  return sections;
}

} // namespace skies::launcher
