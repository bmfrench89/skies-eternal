"""Walks the Twin Dragon Pagoda's rooms (docs/twin-dragon-pagoda.md): the scripts gen_rooms.py
writes, run line by line by a stand-in for the game that knows the few statements they use. No
disc and no picture: what is touched, asked, given and opened, and in which order. That the
game's own compiler takes the scripts is tests/scripting/mod_rooms_tests.c."""

import itertools
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(HERE, "twin_dragon_pagoda"), os.path.join(HERE, "..", "models")]
import gen_rooms  # noqa: E402
import ground  # noqa: E402
import room as room_builder  # noqa: E402

FILES = gen_rooms.files()
KEYS = {letter: keys for letter, _, _, keys, _ in gen_rooms.ROOMS}
BUSY = 0x43F  # the game's own flag: the player cannot move
WON, LOST = 10000, 0


def functions(script):
    """{function: its lines}, comments and blank lines left out."""
    out = {}
    lines = None
    for line in script.splitlines():
        head = re.match(r"function (\w+)\(\)$", line)
        if head:
            lines = out[head[1]] = []
        elif line == "end":
            lines = None
        elif lines is not None and line.strip():
            lines.append(line.strip())
    return out


SCRIPTS = {letter: functions(FILES[f"events/me362{letter}.lua"]) for letter in KEYS}
TEXTS = {letter: set(re.findall(r"^  (\w+) = \{", FILES[f"text/me362{letter}.lua"], re.M)) for letter in KEYS}


def objects(letter):
    """The keys of a room of the mod's own, from its model file."""
    with open(os.path.join(gen_rooms.MOD, "files", "field", f"a362{letter}.mld"), "rb") as f:
        return {record.key for record in ground.records(f.read())}


OBJECTS = {letter: objects(letter) for letter in gen_rooms.OWN}


class Game:
    """A game with the mod on: its flags, items and gold, what was learned, and the room the party is in."""

    def __init__(self, flags=(), items=None):
        self.flags, self.items, self.gold = set(flags), dict(items or {}), 0
        self.said, self.battle, self.counted, self.result = [], None, 0, LOST
        self.learned = []
        self.hidden = set()  # the room's objects that are not shown, by key
        self.start = None
        self.room, self.next = "sky", None

    def enter(self, room):
        self.room = room
        self.hidden = set()
        self.run("init", 0)
        self.run("loop", 0)
        self.run("loop", 0)  # runs on every tick: only the first does anything
        assert BUSY not in self.flags, f"362{room}: the player cannot move after it loads"

    def touch(self, key, answer=0):
        """Touches a thing and gives the `answer`th answer to what it asks. Returns what was said."""
        self.said = []
        self.run(f"M0{key}", answer)
        assert BUSY not in self.flags or self.battle, f"362{self.room} {key}: the player cannot move any more"
        if self.next:
            room, self.next = self.next, None
            if room != "sky":
                self.enter(room)
            self.room = room
        return self.said

    def fight(self, result=WON):
        """The battle an altar asked for ends, and its room loads again."""
        assert self.battle == (1, 255, gen_rooms.STAGE, 3), f"362{self.room} asks for battle {self.battle}"
        asked = [f for f in (*gen_rooms.FIGHTS.values(), gen_rooms.TWINS_FIGHT) if f in self.flags]
        assert len(asked) == 1, f"362{self.room}: the flags of the fights {asked}"
        self.battle, self.result, self.said = None, result, []
        self.enter(self.room)
        assert not self.flags & {*asked}, f"362{self.room}: a fight's flag stays set"
        return asked[0]

    def holds(self, condition):
        for part in condition.split(" and "):
            flag = re.fullmatch(r"flag\(flags\.f(\w{4})\) == ([01])", part)
            if flag:
                true = (int(flag[1], 16) in self.flags) == (flag[2] == "1")
            elif part == "var.v15 == 10000":
                true = self.result == WON
            else:
                assert part == "var.v36 >= 99", part
                true = self.counted >= 99
            if not true:
                return False
        return True

    def run(self, name, answer):
        lines, at = SCRIPTS[self.room][name], 0

        def past(at, wanted):
            """The line after the next of `wanted` at this depth."""
            depth = 0
            while depth or not lines[at].startswith(wanted):
                depth += lines[at].startswith("if ") - (lines[at] == "end")
                at += 1
            return at

        while at < len(lines):
            line = lines[at]
            at += 1
            if line.startswith("if "):
                while not self.holds(re.fullmatch(r"(?:else)?if (.*) then", line)[1]):
                    at = past(at, ("elseif ", "else", "end"))
                    line = lines[at]
                    at += 1
                    if not line.startswith("elseif "):
                        break
            elif line.startswith("else"):  # the end of the part that ran
                at = past(at, "end") + 1
            elif line == "end" or line.startswith("::"):
                pass
            elif line.startswith("goto "):
                at = lines.index(f"::{line[5:]}::")
            elif line == "return":
                return
            else:
                target = self.command(line, answer)
                if target:
                    at = lines.index(f"::{target}::")
        raise AssertionError(f"362{self.room} {name} has no end")

    def command(self, line, answer):
        name, args = re.fullmatch(r"(\w[\w.]*)(?: = |\()(.*?)\)?", line).groups()
        args = [a.strip() for a in args.split(",")] if args else []
        if name in ("set", "clear"):
            flag = int(re.fullmatch(r"flags\.f(\w{4})", args[0])[1], 16)
            assert flag == BUSY or 0xD00 <= flag <= 0xD3F, f"362{self.room} writes flag {flag:#x}"
            (self.flags.add if name == "set" else self.flags.discard)(flag)
        elif name in ("say", "ask"):
            text = next(a for a in args if a.startswith("text."))[5:]
            assert text in TEXTS[self.room], f"362{self.room} has no text {text}"
            self.said.append(text)
        elif name == "switch":
            assert args[0] == "var.answer", line
            return args[args.index(str(answer)) + 1]
        elif name == "add_item":
            self.items[int(args[0])] = min(99, self.items.get(int(args[0]), 0) + 1)
        elif name == "object_shown":
            key = int(args[0])
            assert key in OBJECTS.get(self.room, ()), f"362{self.room} has no object {key}"
            (self.hidden.discard if int(args[1]) else self.hidden.add)(key)
        elif name == "party_learn":
            self.learned.append(tuple(args))
        elif name == "get_item_count":
            self.counted = self.items.get(int(args[0]), 0)
        elif name == "var.gold":
            self.gold += int(re.fullmatch(r"var\.gold \+ (\d+)", args[0])[1])
        elif name == "request_battle":
            self.battle = tuple(int(a) for a in args)
        elif name == "route_command_kind1":
            self.start = tuple(float(a) for a in args[1:])
        elif name == "warp_request_stage":
            place = re.fullmatch(r"files\.(?:me362([a-z])|me099a)_sct", args[0])
            self.next = place[1] or "sky"
        elif name in SCRIPTS[self.room]:
            self.run(name, answer)
        return None


def explore(game, fights=True, start="a"):
    """Touches everything in every room that can be reached, until nothing new comes of it.
    Returns the rooms reached."""
    reached, before = set(), None
    while before != (reached, game.flags, game.items):
        before = (set(reached), set(game.flags), dict(game.items))
        waiting, seen = [start], {start}
        while waiting:
            room = waiting.pop()
            reached.add(room)
            for key in KEYS[room]:
                game.enter(room)
                game.touch(key)
                if game.battle and fights:
                    game.fight()
                elif game.battle:
                    game.battle = None
                    game.flags -= {*gen_rooms.FIGHTS.values(), gen_rooms.TWINS_FIGHT, BUSY}
                elif game.room not in seen and game.room != "sky":
                    seen.add(game.room)
                    waiting.append(game.room)
    return "".join(sorted(reached))


def altars():
    return [(room, key, what[1]) for room, keys in KEYS.items() for key, what in keys.items() if what[0] == "altar"]


class Pagoda(unittest.TestCase):
    def test_the_files_are_what_the_table_writes(self):
        for name, text in FILES.items():
            with open(os.path.join(gen_rooms.MOD, *name.split("/")), encoding="utf-8", newline="") as f:
                self.assertEqual(f.read(), text, f"{name}: run gen_rooms.py again")
        for folder in ("events", "text"):
            here = {n for n in os.listdir(os.path.join(gen_rooms.MOD, folder)) if n.endswith(".lua")}
            self.assertEqual(here, {n.split("/")[1] for n in FILES if n.startswith(folder + "/")})

    def test_the_pagoda_can_be_finished(self):
        game = Game()
        self.assertEqual(explore(game), "abcdefghijklmnopqrstuvwxyz")
        chests = [w for keys in KEYS.values() for w in keys.values() if w[0] == "chest"]
        prizes = {f for f, _ in gen_rooms.SCALES.values()} | {*gen_rooms.BEATEN.values(), gen_rooms.TWINS_FELL}
        self.assertLessEqual(prizes | {w[1] for w in chests}, game.flags)
        self.assertFalse(game.flags & {*gen_rooms.FIGHTS.values(), gen_rooms.TWINS_FIGHT})
        items = [i for w in chests for i in w[2]]
        self.assertEqual(game.items, {i: items.count(i) for i in items})
        self.assertEqual(game.gold, sum(w[3] for w in chests))

    def test_each_floor_opens_with_its_two_scales(self):
        floors = ["abcdefgh", "abcdefghijklmnop", "abcdefghijklmnopqrstuvwx", "abcdefghijklmnopqrstuvwxyz"]
        for floor, rooms in enumerate(floors):
            won = [s for n in range(1, floor + 1) for s in gen_rooms.SEALS[n][2:]]
            game = Game(gen_rooms.SCALES[s][0] for s in won)
            self.assertEqual(explore(game, fights=False), rooms)
            for scale in won:  # one scale of the two is not enough
                game = Game(gen_rooms.SCALES[s][0] for s in won if s != scale)
                self.assertLess(len(explore(game, fights=False)), len(rooms), scale)

    def test_an_altar(self):
        for room, key, scale in altars():
            prize, beaten = gen_rooms.SCALES[scale][0], gen_rooms.BEATEN[scale]
            for flags in ((), (prize,)):  # and a save of the versions that gave the scale without a fight
                game = Game(flags)
                game.enter(room)
                self.assertEqual(game.touch(key, answer=1), [f"k{key}", f"k{key}_ask"])
                self.assertIsNone(game.battle, "Not yet. starts the fight")
                game.touch(key)
                self.assertEqual(game.fight(LOST), gen_rooms.FIGHTS[scale])
                self.assertNotIn(beaten, game.flags, "a lost fight counts as won")
                game.touch(key)
                game.fight()
                self.assertIn(f"k{key}_won", game.said)
                self.assertLessEqual({prize, beaten}, game.flags)
                self.assertEqual(game.touch(key), [f"k{key}_empty"])
                self.assertIsNone(game.battle)

    def test_the_things_a_room_of_its_own_holds(self):
        for room, there in OBJECTS.items():
            script = "\n".join(line for lines in SCRIPTS[room].values() for line in lines)
            shown = {int(k) for k in re.findall(r"object_shown\((\d+), [01]\)", script)}
            self.assertLessEqual({*KEYS[room]} | shown, there, f"362{room}")
            # and what is there to touch, or to come and go, has a use (5020 and up move by themselves)
            self.assertEqual({k for k in there if 4000 <= k < 5020}, {*KEYS[room]} | shown, f"362{room}")

    def test_everything_can_be_walked_to_from_every_way_in(self):
        ones = ground.decompiled_ones()
        for room, own in gen_rooms.OWN.items():
            with open(os.path.join(gen_rooms.MOD, "files", "field", f"a362{room}.mld"), "rb") as f:
                data = f.read()
            for came, ((x, y, z, heading), _) in own["ways"].items():
                with self.subTest(room=room, came=came):
                    *_, problems = room_builder.check(data, ((x, y, z), heading), ones)
                    self.assertEqual(problems, [])

    def looks_right(self, game):
        """Whether the room shows what its flags say, the things that come and go."""
        there = OBJECTS.get(game.room, set())
        hidden = set()
        for what in KEYS[game.room].values():
            if what[0] == "chest":
                hidden.add(gen_rooms.LID_SHUT if what[1] in game.flags else gen_rooms.LID_OPEN)
            elif what[0] == "altar" and gen_rooms.SCALES[what[1]][0] in game.flags:
                hidden |= {gen_rooms.ALTAR_SCALE, gen_rooms.CHARMS}
            elif what[0] == "lantern" and gen_rooms.YEAR[what[1]] not in game.flags:
                hidden.add(gen_rooms.LANTERN + what[1])
            elif what[0] == "shut":
                hidden.add(gen_rooms.DOOR_SEAL if what[3] in game.flags else gen_rooms.LAMPS)
        self.assertEqual(game.hidden, hidden & there, f"362{game.room}")

    def test_a_room_shows_what_its_flags_say(self):
        for room in gen_rooms.OWN:
            game = Game()
            game.enter(room)
            self.looks_right(game)
            for _ in range(2):          # every thing twice, as the chests behind the altars need
                for key, what in KEYS[room].items():
                    if what[0] in ("chest", "altar", "lantern"):
                        game.touch(key)
                        if game.battle:
                            game.fight()
                        self.looks_right(game)      # as it changes
                        game.enter(room)
                        self.looks_right(game)      # and when the room loads again

    def test_the_lanterns_burn_in_the_order_of_the_year(self):
        room, lamps = next((room, {w[1]: k for k, w in keys.items() if w[0] == "lantern"})
                           for room, keys in KEYS.items() if any(w[0] == "lantern" for w in keys.values()))
        door, what = next((k, w) for k, w in KEYS[room].items() if w[0] == "shut")
        year, order = gen_rooms.YEAR, tuple(range(len(gen_rooms.YEAR)))
        for turn in itertools.permutations(order):
            game = Game()
            game.enter(room)
            lit = 0
            for n in turn:
                said = game.touch(lamps[n])
                if n == lit:
                    lit += 1
                    self.assertEqual(said, [f"k{lamps[n]}", *(["year"] if lit == len(order) else [])])
                else:                   # the wrong one: all of them go out
                    lit = 0
                    self.assertEqual(said, [f"k{lamps[n]}", "draught"])
                self.assertEqual(game.flags & {*year}, {*year[:lit]}, turn)
                self.looks_right(game)
            self.assertEqual(turn == order, what[3] in game.flags)
            game.touch(door)
            self.assertEqual((game.said, game.room), ([f"k{door}"], what[1]) if turn == order
                             else ([f"k{door}_shut"], room))
        game = Game()
        game.enter(room)
        self.assertEqual(game.touch(lamps[0], answer=1), [f"k{lamps[0]}"])
        self.assertFalse(game.flags & {*year}, "Not yet. lights the lantern")
        game.touch(lamps[0])
        self.assertEqual((game.touch(lamps[0]), game.flags & {*year}), (["burns"], {year[0]}))

    def test_the_fights_have_their_stage(self):
        """A fight on a stage that is not there ends the game."""
        folder = os.path.join(gen_rooms.MOD, "files", "battle")
        for name in (f"s{gen_rooms.STAGE}.sml", f"s{gen_rooms.STAGE}.sst"):
            self.assertTrue(os.path.isfile(os.path.join(folder, name)), name)

    def test_a_chest_gives_once_and_waits_for_room(self):
        for room, keys in KEYS.items():
            for key, what in keys.items():
                if what[0] != "chest" or not what[2]:
                    continue
                item, count = what[2][0], len(what[2])
                scale = {gen_rooms.SCALES[what[5]][0]} if len(what) > 5 else set()
                if scale:
                    game = Game()
                    game.enter(room)
                    self.assertEqual((game.touch(key), game.items), ([f"k{key}_barred"], {}))
                game = Game(scale, {item: 99})
                game.enter(room)
                self.assertEqual(game.touch(key), [f"k{key}_full"])
                self.assertNotIn(what[1], game.flags)
                game.items[item] = 1
                self.assertEqual(game.touch(key), [f"k{key}"])
                self.assertEqual(game.touch(key), [f"k{key}_empty"])
                self.assertEqual(game.items, {item: 1 + count})

    def test_a_room_of_its_own_begins_at_the_door_he_came_through(self):
        for room, own in gen_rooms.OWN.items():
            first = next(iter(own["ways"].values()))[0]
            for came, (start, _) in own["ways"].items():
                game = Game({f for f, _ in gen_rooms.SCALES.values()} | {gen_rooms.LIFT, *gen_rooms.YEAR})
                game.enter(came)
                key = next(k for k, what in KEYS[came].items() if room in what[1:3])
                game.touch(key, answer=1)
                self.assertEqual(game.room, came)
                self.assertFalse(game.flags & {*gen_rooms.CAME}, f"362{came}: Stay. says where the player comes from")
                game.touch(key)
                self.assertEqual((game.room, game.start), (room, start), f"362{room} from 362{came}")
                self.assertFalse(game.flags & {*gen_rooms.CAME}, f"362{room} keeps the way the player came")
                game.enter(room)        # a save loaded there, or a cheat
                self.assertEqual(game.start, first)

    def test_the_summit_after_the_twins(self):
        game = Game()
        game.enter("z")
        self.assertIn("entry", game.said)
        before = [game.touch(4601), game.touch(4604)]
        game.touch(4600)
        self.assertEqual(game.fight(), gen_rooms.TWINS_FIGHT)
        self.assertEqual(game.said, ["k4600_won"])
        self.assertEqual(game.touch(4600), ["k4600_after"])
        self.assertEqual((before, game.touch(4604)), ([["k4601"], ["k4604"]], ["k4604_after"]))

        # the altar teaches Aika the Dragon Pearl once the twins fell, and says so once
        self.assertEqual(game.learned, [], "the move is learned before the twins fall")
        self.assertNotIn(gen_rooms.PEARL_TAKEN, game.flags)
        move = ("party.aika", str(gen_rooms.PEARL_MOVE))
        self.assertEqual((game.touch(4601), game.learned), (["k4601_awake", "k4601_learned"], [move]))
        self.assertIn(gen_rooms.PEARL_TAKEN, game.flags)
        self.assertEqual((game.touch(4601), game.learned), (["k4601_after"], [move, move]))
        # a save that has the flag and not the move gets it at the next touch
        game = Game({gen_rooms.TWINS_FELL, gen_rooms.PEARL_TAKEN})
        game.enter("z")
        self.assertEqual((game.touch(4601), game.learned), (["k4601_after"], [move]))

    def test_the_altar_teaches_the_move_the_table_adds(self):
        with open(os.path.join(gen_rooms.MOD, "tables", "dragon_pearl.lua"), encoding="utf-8") as f:
            table = f.read()
        # records 26 and 27 of super_moves are the magic ids 62 and 63 (docs/modding/tables.md)
        self.assertIn(f"[{gen_rooms.PEARL_MOVE - 36}] = {{", table)
        name = re.search(r'name = "(.+?)"', table)[1]
        self.assertIn(f"[{name}]".replace(" ", r"\x7F"), FILES["text/me362z.lua"])


if __name__ == "__main__":
    unittest.main()
