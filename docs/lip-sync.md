# Lip sync

`--lip-sync <dir>` makes characters talk. While a line types out in the dialog box, the
speaker's face swaps between the expression the scene chose and a painted open-mouth
version of it, in time with the text, and stops when the text stops. It is off by default:
on the console nobody's mouth ever moves (see [docs/game/faces.md](game/faces.md) for how
the game draws and changes faces).

    skies-eternal --disc <image> --save-anywhere --textures <hd pack> --lip-sync build/lipsync/art

`<dir>` holds the open-mouth paintings, one per face, which
[tools/textures/mouths.py](../tools/textures/mouths.py) paints on your machine from your
own disc. Nothing in it is committed. A face with no painting stays as the game draws it.

## The art

Every face is one texture, so every expression needs its own open-mouth painting: 376
party faces, plus the other characters' faces. A painting is named after the game's
texture and that texture's size, `<name>_<w>x<h>.png` (`tk000192_128x128.png`), and can be
any resolution. Painting over the HD texture pack's faces (`--pack`) keeps the open frame
matching the closed one the player sees.

`mouths.py` works like [repaint.py](texture-packs.md#repainting-without-drift):

1. `select` picks the party's faces (`tkCCCVVV` and `htCCCVVV`, 128 by 128) from a `pack.py index`
   of the disc's model files and writes `speakers.txt` (below).
2. `run` gives Codex each face, plus the game's own open-mouth painting of that
   character's neutral face where the disc has one (Vyse `tk000115`, Aika `tk001114`, Fina
   `tk002115`, Enrique `tk004112`) as the reference for how their open mouth looks. Codex
   paints the same face mid-word; an open mouth is closed nearly shut instead, so the two
   frames still alternate.
3. A painting passes when, away from the mouth, it still lines up with the base face
   (repaint.py's drift check) and the mouth changed. A failure is retried once, then
   left out.
4. Only the mouth is kept: the result is the base face with the painting blended in
   where they differ around the mouth, so the eyes, hair and outline are the base's own
   pixels and never flicker.
5. `sheet` makes a contact sheet to review.

```
python3 tools/textures/pack.py index ~/projects/skiesrebuilt-direct/extracted -o build/texture-index.json
python3 tools/textures/mouths.py select --index build/texture-index.json --dir build/lipsync
python3 tools/textures/mouths.py run --dir build/lipsync --pack <hd pack> --limit 12
python3 tools/textures/mouths.py sheet --dir build/lipsync --pack <hd pack> -o build/lipsync/sheet.webp
```

`run` resumes where it stopped and shares the weekly Codex quota with the texture repaints:
it stops at `--quota-stop` percent (80 by default).

## Speakers

The dialog box names the speaker in text, between Shift-JIS brackets, with no link to the
character on screen, so a name is matched to the start of the speaker's face texture names.
A character can have more than one set of faces: the party's field faces are `tkCCCVVV`,
but some event models carry their own `htCCCVVV` set (the deck scenes of the opening). The
party is built in (Vyse `tk000,ht000` to Gilder `tk005,ht005`). `<dir>/speakers.txt` adds
other characters, one per line, the name as the box shows it and then the prefixes,
separated by commas:

```
Alfonso tc9001,ht9001
King Ixa'taka tc05261
```

The dialog box stores a space inside a name as byte 0x7F; a space in `speakers.txt` matches
it, and `speakers.py` writes the 0x7F.

A prefix can also match a character's textures that aren't faces (Alfonso's `tc900110` is
a jewel); only textures with a painting are ever swapped.

### Learning the other characters

Nothing ties an NPC's name in the dialog box to a texture, so the port learns it from the
scenes: a scene sets the speaker's expression as their line begins (script command 3,
`fn_8015DACC`). With `SKIES_LIP_SYNC=learn=<file>`, the port appends a `line` row each
time a named speaker's line starts and an `expression` row each time a scene sets a face,
with that character's whole list of expressions. Run it over recorded sessions, then:

```
python3 tools/textures/speakers.py report build/lipsync/learn-*.tsv \
    -o build/lipsync/art/speakers.txt --faces build/lipsync/npc-faces.txt
python3 tools/textures/mouths.py select --index build/texture-index.json --dir build/lipsync \
    --names build/lipsync/npc-faces.txt
python3 tools/textures/mouths.py run --dir build/lipsync --pack <play pack>
```

`speakers.py` pairs each line with the expression lists set from 20 frames before it to 3
after (a scene sets the face as the box opens, 12 to 15 frames before the text types) and
votes. An NPC's `tc` and `ht` copies of one face set (Alfonso's `tc9001` and `ht9001`, from
the field and event models) count as one. A speaker is kept when one face set has at least
two votes and 60% of them, and a face set voted for by two speakers goes to the one with
more votes (Alfonso's face changes while others talk to him). It checks itself on the
party, whose faces are known. `--extra` adds lines checked by hand: another spelling of a
name, a speaker heard only once, or one just under the share (King Ixa'taka at 58%). The
faces listed for `mouths.py` are every texture name in the learn files that starts with a
kept prefix.

For a face with no reference pair, the
mouth's box is where Codex's painting changed the face, and a change that is too big or in
the top of the face is rejected. Characters whose scenes never set an expression aren't
learned this way.

## How it works

1. Each frame the dialog box task (`fn_8010D4F4`, state 3) reports the speaker's name,
   whether the text is typing, and the last character revealed
   (`skies_lip_sync_note`).
2. The rhythm comes from the text: the mouth opens on a vowel as it appears (or on any
   letter after a longer closed stretch), stays open a few frames, longer through a run
   of vowels, and closes. It doesn't open on spaces and punctuation, and it shuts when
   the line has finished typing, while the box waits for a button, and when the script
   pauses the text. A
   language mod's letters go by their sound, in Greek and Cyrillic too (`skies_letter_sound`).
3. When the model texture bind (`fn_8029D0F4`) binds a texture whose name starts with
   the speaker's prefix, it asks `skies_lip_sync_bind`. On the speaker's frames the
   painting is loaded if it exists (on a closed frame, so the first open frame doesn't
   wait for the file); on open frames it is bound in place of the game's texture as
   one level, as aurora loads a pack image, with the game's own filters, so it is
   filtered exactly like the pack's closed face.
4. The game's own textures and memory are never changed.

Code: [src/features/dialogue/lip_sync.c](../src/features/dialogue/lip_sync.c), with hooks
in `src/engine/text/message_window.c` and `src/engine/render/material.c`.

## Tunables

`SKIES_LIP_SYNC` takes comma-separated settings:

| Setting | Default | What it does |
| --- | --- | --- |
| `open=<frames>` | 4 | How long the mouth stays open after a vowel. |
| `closed=<frames>` | 3 | The shortest time it stays closed before it can open again. |
| `log=1` | off | Logs each change of speaker and mouth, each painting loaded, and each face with none. |
| `learn=<file>` | off | Appends the rows `speakers.py` learns other characters' faces from. Put it last. |

## Limitations

- Speakers are matched by the name in the dialog box, so another language's names need
  their own lines in `speakers.txt`.
- The paintings match the faces they were painted over. Painted over the HD pack, they
  look sharper than the console's faces when the game runs without it.
- Faces in battle (64 by 64) aren't selected yet.
