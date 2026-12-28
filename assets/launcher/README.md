# Launcher assets

The launcher (docs/launcher.md) draws its sky, clouds, islands and ship itself; these are
its typefaces, compiled into the port by `cmake/EmbedFile.cmake`.

| File | Typeface | Used for |
| --- | --- | --- |
| `Fredoka-Medium.ttf`, `Fredoka-SemiBold.ttf` | Fredoka 2.001 (static instances from Google Fonts) | option names and help |
| `IMFellEnglishSC-Regular.ttf` | IM FELL English SC 3.00 | deck names and Set Sail |
| `MPLUSRounded1c-Medium-log.ttf` | M PLUS Rounded 1c Medium 1.060 (Google Fonts, `ofl/mplusrounded1c`), cut to the characters of code page 932's lead bytes 0x81-0x98 from U+0100 by `tools/language/shift_jis.py font` | the dialogue log's Japanese (docs/dialogue-log.md) |
| `MPLUSRounded1c-Medium-letters.ttf` | the same font, cut to the 588 letters from U+0100 a language mod can use (`assets/language`) by `tools/language/letters.py font` | the dialogue log and the launcher's language list, for a language mod (docs/modding/languages.md) |

All are under the SIL Open Font License 1.1 ([OFL.txt](OFL.txt)), which allows bundling
them with software. The logo is `assets/title/eternal-logo.png`.
