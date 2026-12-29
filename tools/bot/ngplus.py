#!/usr/bin/env python3
"""New Game+ test saves (docs/new-game-plus.md, docs/bot.md).

    ngplus.py tag MIDDLE.gci END.gci OUT.gci [--count 1]
        A save from the middle of the story as New Game+ would have it: MIDDLE's story,
        party order, ship, crew and key items, with END's characters, bag and gold, and the
        tag that makes the enemies rise. Neither input is changed. A MIDDLE in which the
        story holds part of the gold (the party is split) is refused.
    ngplus.py purse SAVE.gci OUT.gci --gold N [--items FROM.gci] [--keep ITEM...]
        SAVE with N gold and, with --items, FROM's items for its own but for those kept:
        a rich test save made ordinary. Prints the items that change.
    ngplus.py show SAVE.gci...
        The party, the gold, the highest story flag and the tag of each.

What carries over is skies_new_game_plus_begin's list (src/features/newgameplus). The saves
are Endymion's: copies stay under build/, out of git.
"""

import argparse
import struct
import sys
from pathlib import Path

IMAGE = 0x40 + 0x1440      # past the directory entry, the banner and the icon (save_data.c)
SIZE = 0x3200
CHECKSUM = 0x31FC
PROGRESS = 0x10            # game_progress in the image
RECORD = 0x5C              # a character's record (character_record.h)
CHARACTERS = 6
ELEMENT, HP, MAX_HP, MP, MAX_MP, KNOCK_OUTS, DEFEATED = 0x0F, 0x18, 0x1A, 0x0D, 0x0E, 0x0C, 0x22
WORN = (0x10, 0x12, 0x14)  # weapon, armor, accessory
PARTY = PROGRESS + 0x328
GOLD = PROGRESS + 0x34C
PUT_BY = 0xC7C            # what the story's script holds of it from session 29 to E17, then gives back
LISTS = (0x354, 0x494, 0x5D4)  # what is worn is counted in these; the items' follows
ITEMS = 0x714
MOST_GOLD = 99999999
CELLS = 80
FLAGS = 0x2370
STORY_FLAGS = 0x240
HAS_BEEN, IN_PARTY = 0x402, 0x408
TAG = 0x2340
NAMES = ("Vyse", "Aika", "Fina", "Drachma", "Enrique", "Gilder")


class Save:
    def __init__(self, path):
        self.data = bytearray(Path(path).read_bytes())
        self.image = self.data[IMAGE:IMAGE + SIZE]
        if len(self.image) != SIZE or self.checksum() != struct.unpack_from(">I", self.image, CHECKSUM)[0]:
            sys.exit(f"ngplus.py: {path}: not a Skies of Arcadia Legends save, or its checksum is wrong")

    def checksum(self):
        total = 0
        for word in struct.unpack(f">{CHECKSUM // 4}I", self.image[:CHECKSUM]):
            total ^= word
        return total

    def write(self, path):
        struct.pack_into(">I", self.image, CHECKSUM, self.checksum())
        self.data[IMAGE:IMAGE + SIZE] = self.image
        Path(path).write_bytes(self.data)

    def flag(self, number):
        return struct.unpack_from(">I", self.image, FLAGS + (number >> 5) * 4)[0] >> (number & 31) & 1

    def party(self):
        return [m for m in struct.unpack_from(">4b", self.image, PARTY) if 0 <= m < CHARACTERS]

    def items(self):
        cells = (struct.unpack_from(">hb", self.image, PROGRESS + ITEMS + 4 * i) for i in range(CELLS))
        return {item: number for item, number in cells if item >= 0 and number > 0}

    def half(self, member, offset):
        return struct.unpack_from(">h", self.image, PROGRESS + member * RECORD + offset)[0]

    def count(self, listed, item, change):
        """Adds to an item's count in a list, as inventory_add_to_list and its opposite do."""
        cells = [PROGRESS + listed + 4 * i for i in range(CELLS)]
        if item < 0:
            return
        for cell in cells:
            held, number = struct.unpack_from(">hb", self.image, cell)
            if held == item and number > 0:
                number += change
                struct.pack_into(">hb", self.image, cell, item if number > 0 else -1, max(number, 0))
                return
        for cell in cells:
            if change > 0 and struct.unpack_from(">hb", self.image, cell)[1] <= 0:
                struct.pack_into(">hb", self.image, cell, item, change)
                return


def refuse_split(save, path):
    held = struct.unpack_from(">i", save.image, PUT_BY)[0]
    if held:
        sys.exit(f"ngplus.py: {path}: the party is split and the story holds {held} gold, which it would give back "
                 "on top; take an earlier save")


def tag(options):
    middle, end = Save(options.middle), Save(options.end)
    refuse_split(middle, options.middle)
    members = 0
    for member in range(CHARACTERS):
        if not (end.flag(HAS_BEEN + member) or end.flag(IN_PARTY + member)):
            continue
        members |= 1 << member
        at = PROGRESS + member * RECORD
        old = bytes(middle.image[at:at + RECORD])
        new = bytearray(end.image[at:at + RECORD])
        new[:0x0B] = old[:0x0B]
        for offset, length in ((ELEMENT, 1), (KNOCK_OUTS, 1), (DEFEATED, 2)):
            new[offset:offset + length] = old[offset:offset + length]
        new[HP:HP + 2] = new[MAX_HP:MAX_HP + 2]
        new[MP] = new[MAX_MP]
        middle.image[at:at + RECORD] = new
    for listed in (*LISTS, ITEMS):
        at = PROGRESS + listed
        middle.image[at:at + 4 * CELLS] = end.image[at:at + 4 * CELLS]
    middle.image[GOLD:GOLD + 4] = end.image[GOLD:GOLD + 4]
    # The lists count what the party wears: END's leave them, MIDDLE's come in.
    for party, change in ((end.party(), -1), (middle.party(), 1)):
        for member in party:
            for listed, worn in zip(LISTS, WORN):
                middle.count(listed, middle.half(member, worn), change)
    middle.image[TAG:TAG + 6] = b"NGP1" + bytes((options.count, members))
    middle.write(options.out)
    print(describe(options.out))


def purse(options):
    save = Save(options.save)
    refuse_split(save, options.save)
    if not 0 <= options.gold <= MOST_GOLD:
        sys.exit(f"ngplus.py: --gold is 0 to {MOST_GOLD}")
    if Path(options.out).resolve() == Path(options.save).resolve():
        sys.exit("ngplus.py: OUT would overwrite SAVE")
    before = save.items()
    if options.items:
        other = Save(options.items).items()
        kept = {item: before[item] for item in options.keep if item in before}
        cells = list({**other, **kept}.items())
        if len(cells) > CELLS:
            sys.exit(f"ngplus.py: {len(cells)} kinds of item, and a bag holds {CELLS}")
        for i in range(CELLS):
            struct.pack_into(">hb", save.image, PROGRESS + ITEMS + 4 * i, *(cells[i] if i < len(cells) else (-1, 0)))
    elif options.keep:
        sys.exit("ngplus.py: --keep goes with --items")
    struct.pack_into(">i", save.image, GOLD, options.gold)
    save.write(options.out)
    after = save.items()
    for item in sorted({*before, *after}):
        if before.get(item, 0) != after.get(item, 0):
            print(f"item {item}: {before.get(item, 0)} to {after.get(item, 0)}")
    print(describe(options.out))


def describe(path):
    save = Save(path)
    party = ", ".join(f"{NAMES[m]} {save.image[PROGRESS + m * RECORD + 0x0B]} "
                      f"({save.half(m, HP)}/{save.half(m, MAX_HP)})" for m in save.party())
    story = max((f for f in range(STORY_FLAGS) if save.flag(f)), default=0)
    image = save.image
    tagged = f"New Game+ {image[TAG + 4]}, carried {image[TAG + 5]:02x}" if image[TAG:TAG + 4] == b"NGP1" else "plain"
    return f"{Path(path).name}: {party}; {struct.unpack_from('>i', image, GOLD)[0]} gold; story flag 0x{story:X}; {tagged}"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    p = sub.add_parser("tag")
    p.add_argument("middle")
    p.add_argument("end")
    p.add_argument("out")
    p.add_argument("--count", type=int, default=1, help="how many games were finished before (1 to 99)")
    p.set_defaults(run=tag)
    p = sub.add_parser("purse")
    p.add_argument("save")
    p.add_argument("out")
    p.add_argument("--gold", type=int, required=True)
    p.add_argument("--items", help="the save whose items to take")
    p.add_argument("--keep", type=int, nargs="+", default=[], help="items of SAVE that stay as they are")
    p.set_defaults(run=purse)
    p = sub.add_parser("show")
    p.add_argument("saves", nargs="+")
    p.set_defaults(run=lambda options: print("\n".join(describe(s) for s in options.saves)))
    options = parser.parse_args()
    options.run(options)


if __name__ == "__main__":
    main()
