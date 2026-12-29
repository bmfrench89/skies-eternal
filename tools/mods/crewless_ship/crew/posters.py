"""The six wanted posters of the lamplighter's board, one picture for all of them.

    python posters.py OUT.png       to look at them

Each is drawn from plain shapes, as the owner saw them in the mod's mock-up: rows of (shape, fill, stroke, its width) on a
sheet of 300 by 240. A shape is a path of the letters M L H V C Q Z, or O x y rx ry for an ellipse, or R x y w h r for a box
with round corners. The letters are the launcher's own fonts (assets/launcher, SIL Open Font License).
"""

import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

FONTS = Path(__file__).resolve().parents[4] / "assets" / "launcher"
COLOURS = {"ink": "#1F3436", "pale": "#EEF3F0", "grey": "#8FA5A3"}
# In the order of their lanterns: the name, where they were last seen, the lantern's colour.
CREW = {"moll": ("Cinder Moll", "Maramba", "#C8452F"), "teague": ("Mossy Teague", "Horteka", "#4F8A3C"),
        "ansa": ("High Ansa", "Mount Kazai", "#2F7BA8"), "hale": ("Doc Hale", "Glacia", "#7B5A9E"),
        "voss": ("Copper Voss", "Esparanza", "#D9A21B"), "hush": ("Mother Hush", "Shrine Island", "#8E9AA0")}
SIZE, ACROSS = 512, 3           # the picture, and how many stand side by side in it
FINE = 4                        # drawn so much larger, for soft edges
FACES = {
    "moll": [      # Moll, wild hair like fire, round goggles and a lit fuse
        ("M30 240 C44 190 100 172 150 172 C200 172 256 190 270 240 Z", "ink", None, 0),
        ("M92 184 L196 240", None, "grey", 10),
        ("O 116 200 11 11", "pale", None, 0),
        ("O 146 216 11 11", "pale", None, 0),
        ("O 150 126 42 48", "pale", None, 0),
        ("M96 156 C68 134 84 104 72 76 C94 86 96 66 102 38 C120 58 124 42 134 12 C146 40 158 36 174 20 C172 "
         "44 188 48 206 40 C198 66 216 78 232 82 C212 102 228 130 204 156 C208 112 188 90 150 90 C112 90 92 "
         "112 96 156 Z", "#F3C65B", None, 0),
        ("M106 120 H194", None, "ink", 7),
        ("O 131 121 17 17", "ink", None, 0),
        ("O 169 121 17 17", "ink", None, 0),
        ("O 126 116 5 5", "pale", None, 0),
        ("O 164 116 5 5", "pale", None, 0),
        ("M124 146 Q150 172 176 146 Q150 154 124 146 Z", "ink", None, 0),
        ("M174 20 C192 0 226 8 232 36", None, "ink", 5),
        ("M233 22 L238 34 L251 36 L241 44 L244 57 L233 50 L222 57 L225 44 L215 36 L228 34 Z", "pale", None, 0),
    ],
    "teague": [      # Teague, a huge cook with a mossy beard, a pot for a hat and a dripping ladle
        ("M4 240 C12 172 80 150 146 150 C214 150 278 172 288 240 Z", "ink", None, 0),
        ("M88 240 L100 176 H192 L206 240 Z", "grey", None, 0),
        ("O 146 102 50 46", "pale", None, 0),
        ("M96 104 C94 150 106 194 122 180 C128 206 140 194 146 212 C154 194 166 206 172 180 C190 192 198 150 "
         "196 104 C184 128 168 122 146 124 C124 122 108 128 96 104 Z", "#B9D27F", None, 0),
        ("M78 74 H214 V84 H78 Z M98 74 L94 22 H198 L194 74 Z", "ink", None, 0),
        ("M94 34 C72 32 72 58 96 56 M198 34 C220 32 220 58 196 56", None, "ink", 7),
        ("M108 32 H150", None, "grey", 5),
        ("O 128 101 5.5 5.5", "ink", None, 0),
        ("O 164 101 5.5 5.5", "ink", None, 0),
        ("M116 90 L136 94 M176 90 L156 94", None, "ink", 5),
        ("M262 240 L252 104", None, "pale", 9),
        ("M224 82 H278 C278 118 224 118 224 82 Z", "pale", None, 0),
        ("M234 104 C228 116 228 124 235 124 C242 124 242 116 234 104 Z M250 112 C243 128 244 140 251 140 C258 "
         "140 258 128 250 112 Z", "#B9D27F", None, 0),
    ],
    "ansa": [      # Ansa, a lookout with a feathered cap peering through a long spyglass, two crows behind
        ("M62 240 C72 196 108 178 146 178 C184 178 222 196 232 240 Z", "ink", None, 0),
        ("M124 176 C92 192 58 172 14 192 C50 196 70 214 104 204 C120 204 160 206 176 184 Z", "pale", None, 0),
        ("O 146 128 38 46", "pale", None, 0),
        ("M102 116 C98 62 194 62 190 116 C168 104 124 104 102 116 Z", "ink", None, 0),
        ("M172 80 C186 46 222 42 230 10 C240 54 214 82 186 98 Z", "pale", None, 0),
        ("M154 112 L206 100 L211 126 L158 132 Z", "ink", None, 0),
        ("M206 96 L266 80 L273 122 L212 130 Z", "grey", None, 0),
        ("M264 74 L276 71 L285 125 L273 128 Z", "ink", None, 0),
        ("M118 126 Q127 133 136 126", None, "ink", 4.5),
        ("M132 154 Q146 160 158 152", None, "ink", 4),
        ("M20 52 C36 36 48 40 56 52 C66 36 82 36 96 50 C80 48 68 56 58 70 C48 56 36 50 20 52 Z", "ink", None, 0),
        ("M16 112 C28 100 38 103 44 112 C52 100 64 100 74 111 C62 109 53 115 45 126 C38 115 28 110 16 112 Z", "ink", None, 0),
    ],
    "hale": [      # Doc Hale, a tall hat and a long beaked doctor"s mask among snowflakes
        ("M52 240 C58 186 104 168 156 164 C206 168 246 186 252 240 Z", "ink", None, 0),
        ("O 164 122 46 54", "ink", None, 0),
        ("M122 90 C156 78 194 94 194 124 C192 150 172 160 152 154 C122 150 70 172 24 200 C44 156 84 110 122 "
         "90 Z", "pale", None, 0),
        ("O 148 116 16 16", "ink", None, 0),
        ("O 148 116 9 9", "#7B5A9E", None, 0),
        ("O 143 111 4 4", "pale", None, 0),
        ("M60 172 C86 154 108 144 126 142", None, "grey", 3.5),
        ("M80 82 C124 64 206 64 246 84 L240 97 C204 80 126 80 86 97 Z M118 76 L124 12 H204 L210 76 Z", "ink", None, 0),
        ("M119 58 H208 L210 74 C180 68 146 68 117 74 Z", "grey", None, 0),
        ("M50 34 V70 M34 43 L66 61 M66 43 L34 61 M262 26 V54 M250 33 L274 47 M274 33 L250 47 M270 128 V158 "
         "M257 135 L283 151 M283 135 L257 151", None, "pale", 4),
    ],
    "voss": [      # Voss, a welder"s mask with a glowing slit and a giant copper hand
        ("M20 240 C28 188 84 168 140 168 C200 168 252 188 262 240 Z", "ink", None, 0),
        ("M92 74 C90 22 190 22 188 74 L184 142 C178 172 102 172 96 142 Z", "#47605F", None, 0),
        ("M92 74 C90 22 190 22 188 74 L186 82 H94 Z", "ink", None, 0),
        ("R 108 94 64 18 5", "#FFF3C4", None, 0),
        ("O 106 132 4 4", "pale", None, 0),
        ("O 174 132 4 4", "pale", None, 0),
        ("M126 138 H154 M126 148 H154", None, "ink", 4),
        ("R 206 206 54 40 0", "#A9552A", None, 0),
        ("R 194 138 80 74 14", "#A9552A", None, 0),
        ("R 195 78 17 70 8", "#A9552A", None, 0),
        ("R 215 62 17 86 8", "#A9552A", None, 0),
        ("R 235 68 17 80 8", "#A9552A", None, 0),
        ("R 255 88 17 60 8", "#A9552A", None, 0),
        ("M200 190 L166 158 C160 148 172 138 182 146 L206 166 Z", "#A9552A", None, 0),
        ("M195 112 H212 M215 104 H232 M235 106 H252 M255 118 H272 M198 150 H270 M206 214 H260", None, "ink", 4),
        ("O 234 181 13 13", "#FFF3C4", None, 0),
        ("M52 24 L24 82 H46 L34 132 L78 66 H54 L74 24 Z", "pale", None, 0),
    ],
    "hush": [      # Mother Hush, veiled in front of the moon with one finger to her lips
        ("O 150 108 98 98", "#E3E9E7", None, 0),
        ("M150 18 C200 18 216 66 218 120 C222 178 252 208 264 240 H36 C48 208 78 178 82 120 C84 66 100 18 150 "
         "18 Z", "ink", None, 0),
        ("O 150 104 38 48", "pale", None, 0),
        ("M120 100 Q130 108 140 100 M160 100 Q170 108 180 100", None, "ink", 4.5),
        ("M112 116 C130 126 170 126 188 116 C188 150 172 172 150 176 C128 172 112 150 112 116 Z", "grey", None, 0),
        ("M134 240 V186 C134 176 143 174 143 166 V130 C143 120 157 120 157 130 V168 H170 C180 168 182 178 182 "
         "188 V240 Z", "pale", "ink", 3.5),
        ("M157 180 H181 M157 194 H182", None, "ink", 3),
        ("M150 30 L154 42 L166 44 L156 51 L159 63 L150 56 L141 63 L144 51 L134 44 L146 42 Z", "#8E9AA0", None, 0),
    ],
}


def rgb(name):
    code = COLOURS.get(name, name)
    return tuple(int(code[k:k + 2], 16) for k in (1, 3, 5))


def lines(path):
    """The lines of a path, each a list of points; curves in sixteen steps."""
    words, out, k, letter = path.split(), [], 0, None
    tokens = []
    for w in words:
        if w[0].isalpha():
            tokens.append(w[0])
            w = w[1:]
        if w:
            tokens.append(float(w))
    at = np.zeros(2)

    def take(n):
        nonlocal k
        got = tokens[k:k + n]
        k += n
        return got
    if tokens[0] == "O":
        x, y, a, b = tokens[1:]
        t = np.linspace(0, 2 * np.pi, 48, endpoint=False)
        return [np.stack([x + a * np.cos(t), y + b * np.sin(t)], 1)]
    if tokens[0] == "R":
        x, y, w, h, r = tokens[1:]
        t = np.linspace(0, np.pi / 2, 6)
        ends = ((x + w - r, y + h - r, 0), (x + r, y + h - r, 1), (x + r, y + r, 2), (x + w - r, y + r, 3))
        return [np.concatenate([np.stack([a + r * np.cos(t + q * np.pi / 2), b + r * np.sin(t + q * np.pi / 2)], 1)
                                for a, b, q in ends])]
    while k < len(tokens):
        if isinstance(tokens[k], str):
            letter = take(1)[0]
        if letter == "M":
            at = np.array(take(2))
            out.append([at])
            letter = "L"
        elif letter == "Z":
            out[-1].append(out[-1][0])
        elif letter in "LHV":
            at = np.array(take(2) if letter == "L" else [take(1)[0], at[1]] if letter == "H" else [at[0], take(1)[0]])
            out[-1].append(at)
        else:
            points = [at] + [np.array(take(2)) for _ in range(3 if letter == "C" else 2)]
            for t in np.linspace(0, 1, 17)[1:]:
                row = points
                while len(row) > 1:
                    row = [a * (1 - t) + b * t for a, b in zip(row, row[1:])]
                out[-1].append(row[0])
            at = points[-1]
    return [np.array(line) for line in out]


def draw(on, shapes, place, scale):
    """The shapes on an ImageDraw, their sheet's corner at `place`."""
    for path, fill, stroke, wide in shapes:
        for line in lines(path):
            points = [tuple(p) for p in np.asarray(place) + line * scale]
            if fill and len(points) > 2:
                on.polygon(points, fill=rgb(fill))
            if stroke:
                on.line(points, fill=rgb(stroke), width=max(1, round(wide * scale)), joint="curve")


def poster(who, wide, high):
    """One poster: old paper, WANTED, the face on its lantern's colour, the name and the place."""
    name, place, colour = CREW[who]
    w, h = wide * FINE, high * FINE
    rng = np.random.default_rng(sum(map(ord, who)))
    rows, columns = np.mgrid[0:h, 0:w]
    paper = np.array([0.93, 0.87, 0.72]) * (1 - 0.10 * np.exp(-np.minimum.reduce(
        [columns, w - columns, rows, h - rows]) / (0.05 * w)))[..., None]
    stains = Image.fromarray((rng.random((9, 6)) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    paper *= (0.93 + 0.09 * np.asarray(stains, float) / 255)[..., None]
    image = Image.fromarray((np.clip(paper, 0, 1) * 255).astype(np.uint8))
    on = ImageDraw.Draw(image)

    def write(text, y, size, font="IMFellEnglishSC-Regular.ttf"):
        letters = ImageFont.truetype(str(FONTS / font), round(size * h))
        while on.textlength(text, font=letters) > 0.88 * w:
            letters = letters.font_variant(size=letters.size - 1)
        on.text((w / 2, y * h), text, font=letters, fill=rgb("ink"), anchor="mm")
    write("WANTED", 0.100, 0.150)
    edge = 0.075 * w
    scale, top = (w - 2 * edge) / 300, 0.195 * h
    picture = Image.new("RGB", (round(300 * scale), round(240 * scale)), rgb(colour))
    draw(ImageDraw.Draw(picture), FACES[who], (0, 0), scale)
    image.paste(picture, (round(edge), round(top)))
    on.rectangle([edge, top, w - edge, top + 240 * scale], outline=rgb("ink"), width=round(0.012 * w))
    write(name, 0.775, 0.105)
    write("last seen: " + place, 0.905, 0.062, "Fredoka-SemiBold.ttf")
    return image.resize((wide, high), Image.LANCZOS)


def corners(k):
    """The poster's corners in the picture: (left, top, right, bottom), 0 to 1, a hair inside its own part."""
    wide, high, hair = SIZE // ACROSS, SIZE // 2, 1.5
    x, y = k % ACROSS * wide, k // ACROSS * high
    return tuple(v / SIZE for v in (x + hair, y + hair, x + wide - hair, y + high - hair))


def sheet():
    """All six, (SIZE, SIZE, 3)."""
    out = Image.new("RGB", (SIZE, SIZE), (236, 222, 184))
    wide, high = SIZE // ACROSS, SIZE // 2
    for k, who in enumerate(CREW):
        out.paste(poster(who, wide, high), (k % ACROSS * wide, k // ACROSS * high))
    return np.asarray(out)


if __name__ == "__main__":
    Image.fromarray(sheet()).save(sys.argv[1])
