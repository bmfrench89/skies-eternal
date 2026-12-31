# 0064: The Chinese disc

Status: accepted (2026-12-31), for the update after 2.2.

*Eternal Arcadia Legends* has a fan translation into Simplified Chinese: the GameCube version by
鸿辉社, based on SGGG's translation of the Dreamcast game. It is passed around as a whole image of the
Japanese disc with the text, the font and many pictures changed. Players asked for it.

**Decision.**

1. **It is a second disc, as the Japanese one is.** The player gives the image as `--jp-disc` over
   their US disc, and Chinese is `--language zh`. The port has no download of it and holds none of
   its text or pictures. Turning it into a language mod (decision 0058) would mean handing out
   somebody else's translation, and a mod's letters are one byte each, too few for Chinese.
2. **The font tells the disc.** Its ID, header and layout are the Japanese disc's. What makes it
   Chinese is what `FontData.jp` draws at the kanji's codes, so the port looks for 54 characters it
   needs itself, by the CRC-32 of their glyphs. A later version of the translation with the same
   font is known too.
3. **The Japanese text map is used as it is** (decision 0048), though the executable's SHA-1 is
   another: the translation wrote over the Japanese words in their places. The header must be the
   Japanese one's, and each text is checked to end before what follows it.
4. **The port finishes 27 words.** They are still the Japanese codes, which the changed font draws as
   unrelated characters. Each is replaced only where the disc holds those exact bytes, so a later
   version that translates them keeps its own words.
5. **`ja` with this disc means `zh`**, since there is no Japanese on it.

**Consequences.** A translation of the Japanese disc into another language would need its own
check of the font and its own code, but the text and pictures come over the same way. What the
translators left in Japanese pictures (enemy ship names, the sonar's label) stays so.
