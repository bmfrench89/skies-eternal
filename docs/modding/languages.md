# Making a language

To play in a translation somebody else made, or for a gentler start on your own, read
[Fan translations](https://www.skieseternal.com/modding/translations.html) on the website. This is
the full reference.

A mod can add a language of its own: a folder with the translated text, which then has its
name in the launcher's language list beside English and Français
([decision 0058](../decisions/0058-language-mods.md)). It works over the US disc and over the
European one, and it can be written in Latin letters with any accent, in Greek or in Cyrillic:
the port draws the letters the game's font does not have. Languages written in other ways
(Chinese, Korean, Arabic, Hebrew) cannot be done this way yet.

There are three commands for it. They run without the game, from a terminal, and `--disc` is
your own disc.

## From nothing

1. **Write the English text out.**

       skies-eternal --disc us.rvz --export-language my-language

   The folder `my-language` is the mod, still in English: `mod.txt`, `speakers.lua`, `menus.lua`
   and a file for each field script under `text/`.

2. **Name it.** In `mod.txt`, give the language its code and its own name for itself:

       name: Skies of Arcadia in Catalan
       author: Your name
       link: https://example.org/skies
       language: ca Català

   The code is 2 to 15 small letters, digits and `-`, and not one of the game's own (`en`, `fr`,
   `es`, `de`, `ja`, `zh`). `name:`, `author:` and `link:` are what the launcher shows of any mod.

3. **Put it with the mods**: move the folder into the scripts folder's `mods/` (the launcher's
   Mods page opens it).

4. **Translate**, in any text editor that saves UTF-8 (they all do today).

5. **Play it**: choose it under Text language in the launcher, or `--language ca`. The port reads
   the files when it starts, so a change shows the next time.

6. **Check it**:

       skies-eternal --disc us.rvz --language ca --check-language report.txt

   The report has a line for each text that is still missing, that is too long for its place, or
   that the game would not understand, and the counts at the end. A line you have not changed
   yet is not missing, so the counts do not tell how far you are.

7. **Make the copy to share**:

       skies-eternal --disc us.rvz --language ca --share-language catala

   The game's own text belongs to its owners, and the files you started from are full of it.
   This writes a copy that has only what you translated: lines still the same as the disc's are
   left out, and they play in English from each player's own disc. Share that folder, never the
   first one. Give the disc you wrote the text out from: the US and European discs word some
   lines differently, and with the other one those would count as yours. Comments you wrote in
   `text/`, `menus.lua` and `speakers.lua` are not copied. (2.0.0 copied `speakers.lua` whole:
   with it, delete the names you did not change from the copy.)

## From a translation patch for the European disc

A patch that replaces one of the European disc's languages (an `.xdelta` file, usually) plays as
it is: patch your disc, give the result to the port as the European disc, and choose the
language it replaced. If the patch replaced Spanish:

    skies-eternal --disc us.rvz --eu-disc patched.iso --language es

If the patch replaced English, give the result as the disc to play from, with no other:

    skies-eternal --disc patched.iso

To make it a language with its own name, which leaves Spanish alone and needs no patched disc,
write its text out from there:

    skies-eternal --disc us.rvz --eu-disc patched.iso --language es --export-language catala

(`--disc patched.iso --export-language portugues` for one that replaced English) and go on from
step 2. The lines go by their names, which the two discs share. For step 7, give
`--eu-disc` your *unpatched* European disc: lines the patch had left in Spanish are then left out
too. Ask the patch's authors before you share their work as a mod.

## The files

**`text/<script>.lua`** is the dialogue of one field script, each message by name. (These examples
are made up.)

```lua
return {
  M0110 = { [[Bon dia!\nJa ets despert?\e]] }, -- Vyse
  M0120 = { speaker = "Un desconegut", [[Qui hi ha?\e]] },
}
```

- `\n` starts a new line and `\e` ends the message. A box holds three lines, four at most, of up
  to 49 letters; the disc's own longest are 47 to 49.
- Keep a `\h( )` a line starts with: it is a box with no name.
- `speaker` is the name over the box, where it is not the one `speakers.lua` gives;
  `speaker = false` shows none.
- A message you leave out, or a whole file, plays in English.
- If a text needs `]]` in it, write `[=[...]=]` around it: it is Lua.

**`speakers.lua`** has the names over the box, once for all scripts:

```lua
return {
  ["Air Pirate"] = "Pirata de l'aire",
}
```

**`menus.lua`** has the menus, items, magic, descriptions and battle messages, by the table the
game keeps each in:

```lua
return {
  WeaponDataTable = { [0] = [[Sabre]] },
  Executable = { [0x802ACC64] = [[Ho vols tornar a provar?]] },
}
```

- Keep every `%s` and `%d`, in the same order: the game puts a name or a number there. A text
  whose signs differ stays English.
- A name may be 31 letters long, and a menu text about half as long again as the longest of the
  disc's own languages. `--check-language` gives the number for each one that is longer, and the
  game cuts it off there. The item lists have room for 17 letters: a longer name is drawn
  with narrower ones. The banner over a battle, which names the move, shows 18.

**`files/`** can hold pictures and any other file of the disc, as in every mod
([files.md](files.md)): the pictures with English words, for one ([language.md](../language.md),
"Pictures with words").

## Letters

The game shows one byte a letter, so a language has 128 letters beside the ASCII ones, capitals
and small ones together. Every alphabet fits but Vietnamese's, which has a few more: the rarest
are then drawn without one of their accents. The log says which, and so does the report. The
letters the port can draw are in `assets/language/letters.bin`, 686 of them; if yours misses one,
tell us.

A language that needs more than this, such as Chinese, needs text of two bytes a letter, as the
Japanese disc's is. That would be a step of its own.

## Saves

A save made in one language loads in any other, as the character's names are the player's own. A
save state holds text already on the screen, which stays in the language it was made in; keep
the mod the same while you use one.
