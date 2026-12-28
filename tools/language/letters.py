#!/usr/bin/env python3
"""Draws the letters a language mod can use and the game's font lacks (assets/language/letters.bin).

    letters.py draw <NotoSansMono[wdth,wght].ttf> [--out assets/language/letters.bin]
    letters.py font <MPLUSRounded1c-Medium.ttf>  the same letters for the dialogue log and the
                                         launcher (assets/launcher/README.md; needs fontTools)
    letters.py forms                     writes src/features/language/letter_forms.h
    letters.py check                     both files are well formed (tests/, tools/checks.sh)
    letters.py sheet <out.png> [text]    a picture of the letters, to look at

The US font (FontData.US) has the ASCII letters, 12 pixels wide in a 24-pixel line; it has no
accented Latin, no Greek and no Cyrillic. A language mod (docs/modding/languages.md) can be
written in any of them, so the port brings the letters itself: Noto Sans Mono's, under the
SIL Open Font License (assets/language/README.md), drawn once here at the game font's size,
weight and heights and kept as pictures. Nothing in the file comes from a disc.

The game font's heights, in rows of its 24: capitals 2 to 21, small letters 7 to 21, tails
to 23. Noto's own proportions differ, so each letter is stretched in two pieces, below and
above the height of an x. The game's i and l are bare strokes, so the accented forms of
those take a bare stroke under Noto's accent.

The file: "SKL1", the number of letters (16 bits, little endian), each letter's Unicode code
(16 bits, little endian, rising), then each letter's picture: 24 rows of 12 pixels, 4 bits a
pixel, the left one in the high half. `draw` needs Pillow; `check` needs nothing.
"""

import argparse
import struct
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LETTERS = ROOT / "assets/language/letters.bin"
FORMS = ROOT / "src/features/language/letter_forms.h"
SCREEN_FONT = ROOT / "assets/launcher/MPLUSRounded1c-Medium-letters.ttf"
MAGIC = b"SKL1"
WIDTH, HEIGHT = 12, 24
GLYPH_BYTES = WIDTH * HEIGHT // 2

# Noto Sans Mono at 1000 units: the height of a capital, of an x, and every letter's width.
CAPITAL, SMALL, ADVANCE = 714, 536, 600
WEIGHT = 450
BASELINE = 21.0
OVERSAMPLE = 16

# Rows and columns of the game font's i and l.
STROKE = (5, 6)
SMALL_TOP, TALL_TOP, STROKE_END = 7, 2, 21

BARE_I = "ìíîïĩīĭįıỉịіїḯ"
BARE_L = "ĺļľŀł"


def characters():
    """The letters, in code order: what the languages of Europe written in Latin, Greek and
    Cyrillic letters use, and Vietnamese."""
    ranges = [(0xA1, 0xFF), (0x100, 0x17F), (0x18F, 0x18F), (0x1A0, 0x1A1), (0x1AF, 0x1B0), (0x1CD, 0x1DC),
              (0x1E2, 0x1E3), (0x1E6, 0x1EB), (0x1F4, 0x1F5), (0x1FA, 0x1FF), (0x218, 0x21B), (0x232, 0x233),
              (0x259, 0x259), (0x386, 0x386), (0x388, 0x38A), (0x38C, 0x38C), (0x38E, 0x3A1), (0x3A3, 0x3CE),
              (0x400, 0x45F), (0x462, 0x463), (0x472, 0x475), (0x490, 0x4C0), (0x4CF, 0x4F9),
              (0x1E02, 0x1E03), (0x1E0A, 0x1E0D), (0x1E1E, 0x1E1F), (0x1E24, 0x1E25), (0x1E32, 0x1E33),
              (0x1E36, 0x1E37), (0x1E40, 0x1E47), (0x1E56, 0x1E57), (0x1E5A, 0x1E5B), (0x1E60, 0x1E63),
              (0x1E6A, 0x1E6D), (0x1E80, 0x1E85), (0x1E92, 0x1E93), (0x1E9E, 0x1E9E), (0x1EA0, 0x1EF9),
              (0x2013, 0x2015), (0x2018, 0x201A), (0x201C, 0x201E), (0x2020, 0x2022), (0x2026, 0x2026),
              (0x2030, 0x2030), (0x2039, 0x203A), (0x20AC, 0x20AC), (0x20BA, 0x20BA), (0x20BD, 0x20BD),
              (0x2116, 0x2116), (0x2122, 0x2122)]
    out = []
    for first, last in ranges:
        for code in range(first, last + 1):
            if code == 0xAD or unicodedata.category(chr(code)) in ("Cn", "Mn", "Cf"):
                continue
            out.append(code)
    out += [0x192, 0x2C6, 0x2DC]  # the rest of Windows-1252
    return sorted(set(out))


def heights(char, top, bottom):
    """Pairs of (height in the font, row in the game's line), rising: where each part goes."""
    low = (-max(bottom, 1), BASELINE + min(2.6, max(bottom, 1) * 19.0 / CAPITAL))
    capital = char.lower() != char
    if capital:
        if top <= CAPITAL * 1.05:
            return [low, (0, BASELINE), (CAPITAL, 2.0), (CAPITAL * 1.1, 0.2)]
        return [low, (0, BASELINE), (CAPITAL, 6.2), (top, 0.4)]
    if top <= SMALL * 1.06:
        return [low, (0, BASELINE), (SMALL, 7.0), (CAPITAL, 2.0)]
    if unicodedata.decomposition(char) and unicodedata.category(char) == "Ll" and top < CAPITAL * 1.35:
        return [low, (0, BASELINE), (SMALL, 7.0), (top, 1.2)]
    return [low, (0, BASELINE), (SMALL, 7.0), (max(top, CAPITAL), 2.0)]


def draw_letter(font, char):
    """The letter as 24 rows of 12 values, 0 to 255."""
    from PIL import Image, ImageDraw
    big = Image.new("L", (1600, 2400), 0)
    ImageDraw.Draw(big).text((400, 1600), char, font=font, fill=255, anchor="ls")
    box = big.getbbox()
    if box is None:
        raise SystemExit(f"letters.py: the font has nothing for U+{ord(char):04X}")
    pieces = heights(char, 1600 - box[1], box[3] - 1600)
    out = Image.new("L", (WIDTH * OVERSAMPLE, HEIGHT * OVERSAMPLE), 0)
    for (font_low, row_low), (font_high, row_high) in zip(pieces, pieces[1:]):
        top, end = int(round(row_high * OVERSAMPLE)), int(round(row_low * OVERSAMPLE))
        if end <= top:
            continue
        corners = (400, 1600 - font_high, 400, 1600 - font_low, 400 + ADVANCE, 1600 - font_low, 400 + ADVANCE,
                   1600 - font_high)
        out.paste(big.transform((out.width, end - top), Image.QUAD, corners, Image.BILINEAR), (0, top))
    small = out.resize((WIDTH, HEIGHT), Image.BOX)
    values = small.tobytes()
    rows = [[min(255, values[y * WIDTH + x] * 5 // 4) for x in range(WIDTH)] for y in range(HEIGHT)]
    return bare(char, rows)


def bare(char, rows):
    """An accented i or l with the game font's bare stroke under its accent."""
    if char in BARE_I:
        for y in range(SMALL_TOP - 1, STROKE_END):
            rows[y] = [0] * WIDTH
        top = SMALL_TOP
    elif char in BARE_L:
        above = char == "ĺ"
        for y in range(HEIGHT):
            if above and y < 4 or y >= STROKE_END:
                continue
            keep = 9 if char == "ŀ" else 8
            rows[y] = [v if char in "ľŀ" and x >= keep and y < 16 else 0 for x, v in enumerate(rows[y])]
        top = 5 if above else TALL_TOP
        if char == "ł":
            for y, first in ((8, 7), (9, 7), (10, 6), (11, 4), (12, 3), (13, 3)):
                for x in range(first, first + 3 - (y in (8, 13))):
                    rows[y][x] = 255
    else:
        return rows
    for y in range(top, STROKE_END):
        for x in STROKE:
            rows[y][x] = 255
    return rows


def pack(rows):
    out = bytearray()
    for row in rows:
        level = [min(15, (v + 8) // 17) for v in row]
        out += bytes(level[x] << 4 | level[x + 1] for x in range(0, WIDTH, 2))
    return bytes(out)


def draw(font_path, out):
    from PIL import ImageFont
    font = ImageFont.truetype(str(font_path), 1000)
    axes = [bytes(a["name"]) if not isinstance(a["name"], str) else a["name"].encode() for a in font.get_variation_axes()]
    font.set_variation_by_axes([WEIGHT if name == b"Weight" else 100 for name in axes])
    codes = [c for c in characters() if has_glyph(font, chr(c))]
    missing = [f"U+{c:04X}" for c in characters() if c not in codes]
    data = MAGIC + struct.pack("<H", len(codes)) + struct.pack(f"<{len(codes)}H", *codes)
    data += b"".join(pack(draw_letter(font, chr(c))) for c in codes)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(data)
    print(f"{out}: {len(codes)} letters, {len(data)} bytes" + (f"; not in the font: {' '.join(missing)}" if missing else ""))


def cut_font(source):
    import shift_jis
    shift_jis.cut_font(str(source), str(SCREEN_FONT), [c for c in sorted(read()) if c >= 0x100])


def has_glyph(font, char):
    return bytes(font.getmask(char)) != bytes(font.getmask("\U000E0001")) if char != "\U000E0001" else False


def read(path=LETTERS):
    """{code: rows of 0 to 15}, or a ValueError."""
    data = Path(path).read_bytes()
    if data[:4] != MAGIC:
        raise ValueError("not a letters file")
    count = struct.unpack_from("<H", data, 4)[0]
    codes = struct.unpack_from(f"<{count}H", data, 6)
    if list(codes) != sorted(set(codes)):
        raise ValueError("the letters are not in rising order")
    if len(data) != 6 + count * (2 + GLYPH_BYTES):
        raise ValueError("the file's length does not fit its count")
    out = {}
    for i, code in enumerate(codes):
        glyph = data[6 + count * 2 + i * GLYPH_BYTES:][:GLYPH_BYTES]
        out[code] = [[glyph[y * 6 + x // 2] >> (0 if x & 1 else 4) & 15 for x in range(WIDTH)] for y in range(HEIGHT)]
    return out


def forms_text():
    """The C table of the letters that are another letter with a mark: what an accent typed on
    its own joins, and the letter to fall back to without it."""
    rows = []
    for code in sorted(read()):
        parts = unicodedata.normalize("NFD", chr(code))
        if len(parts) < 2 or not all(unicodedata.combining(c) for c in parts[1:]):
            continue
        shorter = unicodedata.normalize("NFC", parts[:-1])
        if len(shorter) == 1:
            rows.append((code, ord(shorter), ord(parts[-1])))
        # A letter with two marks can be typed with them in the other order (Vietnamese).
        if len(parts) == 3:
            other = unicodedata.normalize("NFC", parts[0] + parts[2])
            if len(other) == 1 and unicodedata.normalize("NFC", other + parts[1]) == chr(code):
                rows.append((code, ord(other), ord(parts[1])))
    lines = [f"    {{0x{code:04X}, 0x{base:04X}, 0x{mark:04X}}}," for code, base, mark in rows]
    return "\n".join(["/*",
                      " * Generated by tools/language/letters.py forms from assets/language/letters.bin and Unicode's",
                      " * decompositions. Do not edit. Each row: a letter, the same letter without its last mark, and",
                      " * the mark (text_page.c).", " */", "",
                      "static const uint16_t letter_forms[][3] = {", *lines, "};", ""])


def check():
    letters = read()
    problems = [f"U+{code:04X} is blank" for code, rows in letters.items() if not any(map(any, rows))]
    for code in range(0x80, 0x100):
        try:
            char = ord(bytes([code]).decode("cp1252"))
        except UnicodeDecodeError:
            continue
        if char not in letters and char not in (0xA0, 0xAD):
            problems.append(f"U+{char:04X}, of Windows-1252, is missing")
    if FORMS.read_text(encoding="utf-8") != forms_text():
        problems.append(f"{FORMS.relative_to(ROOT)} is stale: run letters.py forms")
    for problem in problems:
        print(f"letters.py: {problem}", file=sys.stderr)
    print(f"{LETTERS.relative_to(ROOT)}: {len(letters)} letters")
    return 1 if problems else 0


def sheet(out, text):
    from PIL import Image
    letters = read()
    lines = text.split("\n") if text else ["".join(map(chr, sorted(letters)[i:i + 48])) for i in range(0, len(letters), 48)]
    image = Image.new("L", (WIDTH * max(map(len, lines)), 26 * len(lines)), 40)
    for row, line in enumerate(lines):
        for column, char in enumerate(line):
            for y, values in enumerate(letters.get(ord(char), [])):
                for x, value in enumerate(values):
                    image.putpixel((column * WIDTH + x, row * 26 + y), value * 17)
    image.resize((image.width * 2, image.height * 2), Image.NEAREST).save(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    one = commands.add_parser("draw")
    one.add_argument("font", type=Path)
    one.add_argument("--out", type=Path, default=LETTERS)
    one = commands.add_parser("font")
    one.add_argument("font", type=Path)
    commands.add_parser("forms")
    commands.add_parser("check")
    one = commands.add_parser("sheet")
    one.add_argument("out", type=Path)
    one.add_argument("text", nargs="?")
    args = parser.parse_args()
    if args.command == "draw":
        draw(args.font, args.out)
        FORMS.write_text(forms_text(), encoding="utf-8")
    elif args.command == "font":
        cut_font(args.font)
    elif args.command == "forms":
        FORMS.write_text(forms_text(), encoding="utf-8")
    elif args.command == "check":
        return check()
    else:
        sheet(args.out, args.text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
