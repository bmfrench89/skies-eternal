# The letters a language mod can use

A language mod (docs/modding/languages.md) can be written in letters the game's own font
does not have: the US disc's `FontData.US` has the ASCII letters and no accents, Greek or
Cyrillic. The game draws those from here (`src/features/language/letters.c`), compiled in
by `cmake/EmbedFile.cmake`.

| File | What it is |
| --- | --- |
| `letters.bin` | 686 letters as 12x24 pictures of 16 greys: Latin with its accents (Vietnamese too), Greek, Cyrillic, and Windows-1252's signs. Drawn from Noto Sans Mono (Copyright 2022 The Noto Project Authors, https://github.com/notofonts/latin-greek-cyrillic) by `tools/language/letters.py`, at the game font's size, weight and heights. |
| `OFL.txt` | Noto Sans Mono's licence, the SIL Open Font License 1.1, unchanged. The packages carry it with the other licences. |

To draw them again, or to add one, take `NotoSansMono[wdth,wght].ttf` from
https://github.com/google/fonts/tree/main/ofl/notosansmono and run
`tools/language/letters.py draw <the font>` (needs Pillow). `letters.py sheet out.png` makes
a picture of the result. Nothing here comes from a disc.
