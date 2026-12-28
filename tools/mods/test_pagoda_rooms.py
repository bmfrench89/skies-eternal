"""Walks the Twin Dragon Pagoda's rooms (docs/twin-dragon-pagoda.md): the scripts gen_rooms.py
writes, run line by line by a stand-in for the game that knows the few statements they use. No
disc and no picture: what is touched, asked, given and opened, and in which order. That the
game's own compiler takes the scripts is tests/scripting/mod_rooms_tests.c."""

import itertools
import math
import os
import re
import struct
import sys
import unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(HERE, "twin_dragon_pagoda"), os.path.join(HERE, "..", "models")]
import encounters  # noqa: E402
import gen_rooms  # noqa: E402
import ground  # noqa: E402
import room as room_builder  # noqa: E402
import walk  # noqa: E402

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
        self.bare = set()    # and those whose floor is taken away
        self.start, self.stayed = None, False   # where the script put the player; or left there by a battle
        self.frame, self.waiting, self.winds = 0, [], []  # what `later` put off; the pushes of wind and lightning
        self.room, self.next = "sky", None

    def enter(self, room):
        self.room = room
        self.hidden, self.bare = set(), set()
        self.waiting, self.winds = [], []  # a room starts with no command still running
        self.start, self.stayed = None, False
        self.run("init", 0)
        self.run("loop", 0)
        self.run("loop", 0)  # runs on every tick: only the first does anything
        assert BUSY not in self.flags, f"362{room}: the player cannot move after it loads"

    def tick(self):
        """One frame: what `later` put off to it, then a round of loop()."""
        self.frame += 1
        due = [line for frame, line in self.waiting if frame <= self.frame]
        self.waiting = [(frame, line) for frame, line in self.waiting if frame > self.frame]
        for line in due:
            self.command(line, 0)
        self.run("loop", 0)

    def touch(self, key, answer=0):
        """Touches a thing and gives the `answer`th answer to what it asks. Returns what was said."""
        self.said = []
        self.run(f"M0{key}", answer)
        assert BUSY not in self.flags or self.battle, f"362{self.room} {key}: the player cannot move any more"
        if self.next:
            room, self.next = self.next, None
            self.result = LOST  # var.v15 says 10000 only as a room loads back from a battle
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

    def random_battle(self):
        """A random battle is won, and the room loads again."""
        self.result, self.said = WON, []
        self.enter(self.room)
        self.result = LOST

    def holds(self, condition):
        for part in condition.split(" and "):
            flag = re.fullmatch(r"flag\(flags\.f(\w{4})\) == ([01])", part)
            if flag:
                true = (int(flag[1], 16) in self.flags) == (flag[2] == "1")
            elif part == "var.v15 == 10000":
                true = self.result == WON
            else:
                counted = re.fullmatch(r"var\.v36 (>=|==) (\d+)", part)
                assert counted, part
                true = self.counted == int(counted[2]) or counted[1] == ">=" and self.counted > int(counted[2])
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
        later = re.fullmatch(r"go\.later\((\d+), function\(\) (.*) end\)", line)
        if later:
            self.waiting.append((self.frame + int(later[1]), later[2]))
            return None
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
        elif name == "collision_select_entry":
            key = int(args[0])
            assert key in OBJECTS.get(self.room, ()) and args[1] in ("0", "-1"), f"362{self.room}: {line}"
            (self.bare.add if args[1] == "-1" else self.bare.discard)(key)
        elif name == "party_learn":
            self.learned.append(tuple(args))
        elif name == "get_item_count":
            self.counted = self.items.get(int(args[0]), 0)
        elif name == "var.gold":
            self.gold += int(re.fullmatch(r"var\.gold \+ (\d+)", args[0])[1])
        elif name == "player_push":
            *push, frames = (float(a) for a in args)
            self.winds.append((self.frame, self.frame + int(frames), *push))
        elif name == "request_battle":
            self.battle = tuple(int(a) for a in args)
        elif name == "apply_route_snapshot":
            self.stayed = True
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


def awake(room):
    """The flags a room's altar waits for."""
    return {what[4] for what in KEYS[room].values() if what[0] == "altar" and len(what) > 4}


def floors(room, bare):
    """A room of the mod's own to walk in, without the floors of the objects in `bare`."""
    with open(os.path.join(gen_rooms.MOD, "files", "field", f"a362{room}.mld"), "rb") as f:
        out = walk.Room(f.read(), ground.decompiled_ones())
    out.meshes = [mesh for mesh in out.meshes if mesh.key not in bare]
    for mesh in out.meshes:
        mesh.links = [link for link in mesh.links if link.key not in bare]
    return out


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
                if awake(room):         # it sleeps until the room's puzzle is done
                    self.assertEqual(game.touch(key), [f"k{key}_asleep"])
                    self.assertIsNone(game.battle)
                    game.flags |= awake(room)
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
                game.flags -= awake(room)       # a save from before the puzzle was there
                self.assertEqual(game.touch(key), [f"k{key}_empty"])

    def test_the_things_a_room_of_its_own_holds(self):
        for room, there in OBJECTS.items():
            script = "\n".join(line for lines in SCRIPTS[room].values() for line in lines)
            shown = {int(k) for k in re.findall(r"(?:object_shown|collision_select_entry)\((\d+), -?[01]\)", script)}
            self.assertLessEqual({*KEYS[room]} | shown, there, f"362{room}")
            # and what is there to touch, or to come and go, has a use (5020 to 5099 move by themselves)
            moving = {*range(5020, 5100)}
            self.assertEqual({k for k in there if 4000 <= k} - moving, {*KEYS[room]} | shown - moving, f"362{room}")

    def test_everything_can_be_walked_to_from_every_way_in(self):
        ones = ground.decompiled_ones()
        for room, own in gen_rooms.OWN.items():
            with open(os.path.join(gen_rooms.MOD, "files", "field", f"a362{room}.mld"), "rb") as f:
                data = f.read()
            for came, ((x, y, z, heading), _) in own["ways"].items():
                with self.subTest(room=room, came=came):
                    *_, problems = room_builder.check(data, ((x, y, z), heading), ones)
                    self.assertEqual(problems, [])

    def test_the_camera_has_room_behind_whoever_comes_in(self):
        """It rests 4 units before the floor's edge behind the player. Nearer than 10 to them it looks down on a head
        that fills the picture."""
        for room, own in gen_rooms.OWN.items():
            there = floors(room, set())
            for came, ((x, y, z, heading), (dx, _, dz)) in own["ways"].items():
                away = math.hypot(dx, dz)
                spots = [(x + dx / away * n, z + dz / away * n) for n in range(30)]
                clear = next((n for n, spot in enumerate(spots)
                              if not any(mesh.height(*spot) for mesh in there.meshes)), 30)
                self.assertGreaterEqual(clear - 4, 10, f"362{room} from 362{came}")

    def looks_right(self, game):
        """Whether the room shows what its flags say, the things that come and go."""
        there = OBJECTS.get(game.room, set())
        hidden, bare = set(), set()
        for what in KEYS[game.room].values():
            if what[0] == "chest":
                hidden |= {gen_rooms.LID_SHUT} if what[1] in game.flags else {gen_rooms.LID_OPEN, gen_rooms.LID_GLOW}
            elif what[0] == "altar":
                if gen_rooms.SCALES[what[1]][0] in game.flags:
                    hidden |= {gen_rooms.ALTAR_SCALE, gen_rooms.SCALE_GLOW, gen_rooms.CHARMS}
                if len(what) > 4 and what[4] not in game.flags:
                    hidden.add(gen_rooms.LAMPS)
            elif what[0] == "bell" and gen_rooms.BELLS[what[1]] not in game.flags:
                hidden.add(gen_rooms.BELL + what[1])
            elif what[0] == "lantern" and gen_rooms.YEAR[what[1]] not in game.flags:
                hidden |= {gen_rooms.LANTERN + what[1], gen_rooms.LANTERN_GLOW + what[1]}
            elif what[0] == "shut" and game.room not in gen_rooms.AIRY | {"a", "z"}:
                hidden |= ({gen_rooms.DOOR_SEAL} if what[3] in game.flags
                           else {gen_rooms.LAMPS, gen_rooms.LAMPS_GLOW})
            elif what[0] == "hidden" and len(what) > 5:
                hidden.add(gen_rooms.CRACK if what[3] in game.flags else gen_rooms.GAP)
            elif what[0] == "sluice":
                hidden.add(gen_rooms.POOL_HALF + what[1])       # there for a moment only
                if gen_rooms.POOLS[what[1]] in game.flags:
                    hidden |= {first + what[1] for first in (gen_rooms.POOL_FULL, gen_rooms.POOL_RAIN,
                                                             gen_rooms.POOL_GATE)}
                bare = {gen_rooms.POOL_LID if gen_rooms.POOLS[-1] in game.flags else gen_rooms.POOL_BED}
        if game.room in gen_rooms.AIRY:
            hidden.add(gen_rooms.WINDY if gen_rooms.DRUM in game.flags else gen_rooms.STILL)
        if game.room == "k":
            hidden.add(gen_rooms.GUST)
        if game.room in gen_rooms.STORMY:
            hidden.add(gen_rooms.FLASH)
        if game.room == "t":
            hidden |= {first + n for first in (gen_rooms.BOLT, gen_rooms.WARN) for n in range(len(gen_rooms.BOLT_X))}
        if game.room == "y" and gen_rooms.TWINS_FELL in game.flags:
            hidden.add(gen_rooms.TAILS)
        if game.room == "a":
            hidden.add(gen_rooms.STORM_SKY if gen_rooms.TWINS_FELL in game.flags else gen_rooms.CLEAR_SHINE)
        if game.room == "z":
            hidden |= ({gen_rooms.TWINS, gen_rooms.STORM_SKY, gen_rooms.STORM_SHINE, *gen_rooms.RAIN, gen_rooms.DRIFT}
                       if gen_rooms.TWINS_FELL in game.flags
                       else {gen_rooms.CLEAR_SKY, gen_rooms.CLEAR_SHINE, gen_rooms.PEARL_GLOW})
            if gen_rooms.PEARL_TAKEN in game.flags:
                hidden |= {gen_rooms.PEARL, gen_rooms.PEARL_GLOW}
        self.assertEqual((game.hidden, game.bare), (hidden & there, bare), f"362{game.room}")

    def test_a_room_shows_what_its_flags_say(self):
        for room, flags in itertools.product(gen_rooms.OWN, ((), (gen_rooms.TWINS_FELL,))):
            game = Game(flags)
            game.enter(room)
            self.looks_right(game)
            for _ in range(2):          # every thing twice, as the chests behind the altars need
                for key, what in KEYS[room].items():
                    if what[0] in ("chest", "altar", "lantern", "bell", "drum", "hidden", "sluice", "twins",
                                   "pearl"):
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

    def test_the_bells_wake_the_tengu_lord_in_the_tablets_order(self):
        room = next(room for room, keys in KEYS.items() if any(w[0] == "bell" for w in keys.values()))
        bells = [key for _, key in sorted((w[1], k) for k, w in KEYS[room].items() if w[0] == "bell")]
        self.assertIn("High, low, low, high, and the middle last", KEYS["n"][4602][1])
        notes = ["High", "low", "low", "high", "middle"]
        sound = ["high" if "small bell" in KEYS[room][k][2] else "low" if "great bell" in KEYS[room][k][2]
                 else "middle"
                 for k in bells]
        self.assertEqual(sound, [n.lower() for n in notes])
        right = 0
        for turn in itertools.permutations(range(len(bells))):
            game = Game()
            game.enter(room)
            rung = []
            for n in turn:
                said = game.touch(bells[n])
                if sound[n] == sound[len(rung)]:
                    rung.append(n)
                    self.assertEqual(said, [f"k{bells[n]}", *(["awake"] if len(rung) == len(bells) else [])], turn)
                else:
                    rung = []
                    self.assertEqual(said, [f"k{bells[n]}", "silence"], turn)
                self.assertEqual(game.flags & {*gen_rooms.BELLS}, {gen_rooms.BELLS[k] for k in rung}, turn)
                self.looks_right(game)
            right += len(rung) == len(bells)
            self.assertEqual(awake(room) <= game.flags, len(rung) == len(bells))
        self.assertEqual(right, 4)      # either high one first, either low one
        game = Game()
        game.enter(room)
        self.assertEqual(game.touch(bells[0], answer=1), [f"k{bells[0]}"])
        self.assertFalse(game.flags & {*gen_rooms.BELLS}, "Leave it. rings the bell")
        game.touch(bells[0])
        self.assertEqual((game.touch(bells[0]), game.flags & {*gen_rooms.BELLS}), (["sounds"], {gen_rooms.BELLS[0]}))

    def test_the_pools_drain_from_the_lowest_up_and_free_the_beds(self):
        room, wheels = next((room, {w[1]: k for k, w in keys.items() if w[0] == "sluice"})
                            for room, keys in KEYS.items() if any(w[0] == "sluice" for w in keys.values()))
        pools, order = gen_rooms.POOLS, tuple(range(len(gen_rooms.POOLS)))
        for turn in itertools.permutations(order):
            game = Game()
            game.enter(room)
            dry = 0
            for n in turn:
                said = game.touch(wheels[n])
                if n == dry:
                    dry += 1
                    self.assertEqual(said, [f"k{wheels[n]}", f"k{wheels[n]}_dry"])
                else:                   # the pool below is full: the gate falls shut
                    self.assertEqual(said, [f"k{wheels[n]}", "full"])
                self.assertEqual(game.flags & {*pools}, {*pools[:dry]}, turn)
                self.looks_right(game)
            self.assertEqual(turn == order, len(game.flags & {*pools}) == len(pools))
        game = Game()
        game.enter(room)
        self.assertEqual(game.touch(wheels[0], answer=1), [f"k{wheels[0]}"])
        self.assertFalse(game.flags & {*pools}, "Leave it. turns the wheel")
        game.touch(wheels[0])
        self.assertEqual((game.touch(wheels[0]), game.flags & {*pools}), (["dry"], {pools[0]}))

    def test_the_pools_bar_the_way_until_they_are_empty(self):
        """Who comes in from the west walks to all three wheels, and through the beds to the shrine's doors only
        once they are dry. Who comes back from the shrine finds them dry."""
        def reached(game):
            there = floors("w", game.bare)
            places = there.walk(game.start[:3])
            return {box.key for box in there.boxes if there.reach(box, places)}

        shrine = next(k for k, w in KEYS["w"].items() if w[1] == "x")
        wheels = [k for _, k in sorted((w[1], k) for k, w in KEYS["w"].items() if w[0] == "sluice")]
        game = Game()
        game.enter("w")
        for wheel in wheels:
            self.assertEqual(reached(game), {*KEYS["w"]} - {shrine})
            game.touch(wheel)
        self.assertEqual(reached(game), {*KEYS["w"]})
        game = Game()                   # by the lift and down again, or a save of the time before the pools
        game.enter("x")
        game.touch(next(k for k, w in KEYS["x"].items() if w[1] == "w"))
        self.assertEqual((game.room, game.flags & {*gen_rooms.POOLS}), ("w", {*gen_rooms.POOLS}))
        self.assertEqual(reached(game), {*KEYS["w"]})
        self.looks_right(game)

    def test_the_second_screens_notes(self):
        """mod.txt: every room begins with its name, and what is ticked off is a flag the rooms set."""
        with open(os.path.join(gen_rooms.MOD, "mod.txt"), encoding="utf-8") as f:
            text = f.read()
        names = {letter: name for letter, name, *_ in gen_rooms.ROOMS}
        notes = re.findall(r"^note: 362 ([a-z-]+) (?:0x([0-9A-F]+) )?(.+)$", text, re.M)
        self.assertEqual(len(notes), text.count("note:"))
        shown = {letter: [] for letter in KEYS}
        for rooms, flag, line in notes:
            self.assertLessEqual(len(line), 27, line)
            for first, last in re.findall(r"([a-z])(?:-([a-z]))?", rooms):
                for letter in map(chr, range(ord(first), ord(last or first) + 1)):
                    shown[letter].append((flag, line))
        known = {f: n for f, n in gen_rooms.SCALES.values()} | {f: None for f, *_ in gen_rooms.SEALS.values()}
        known |= {gen_rooms.LIFT: None, gen_rooms.TWINS_FELL: None, gen_rooms.PEARL_TAKEN: None}
        for letter, lines in shown.items():
            self.assertLessEqual(len(lines), 6, letter)
            self.assertEqual([flag for flag, _ in lines].count(""), 1, letter)
            self.assertLessEqual(set(lines[0][1].lower().split()), set(names[letter].lower().split()), letter)
            for flag, line in lines[1:]:
                self.assertIn(int(flag, 16), known)
                self.assertIn(known[int(flag, 16)], (None, line))

    def test_no_way_is_a_squeeze(self):
        """Everything to touch is reached over floor with room to turn. The stones before the waterfall were as
        narrow as the game allows, and on the Thor whoever stepped off their middle line was stuck."""
        for room, keys in KEYS.items():
            game = Game()
            game.enter(room)
            there = floors(room, game.bare)
            narrow, wide = there.walk(game.start[:3]), there.walk(game.start[:3], ways=5)
            for box in there.boxes:
                if box.key in keys and there.reach(box, narrow):
                    self.assertTrue(there.reach(box, wide), f"362{room} {box.key}")
                    # ... and there is room to turn round in front of it: the feet go 6.8 ahead of the middle, so
                    # on the 13 units of the first wider stones whoever came facing south could not face the fall.
                    at = there.reach(box, wide)
                    ahead = math.radians(at.heading)
                    self.assertTrue(any(math.dist(at.position, (x, y, z)) <= 14.0 and
                                        there.fits(mesh, x, y, z, ahead) and there.fits(mesh, x, y, z, ahead + math.pi)
                                        for x, y, z, mesh in wide.values()), f"362{room} {box.key}: no room to turn")

    def test_the_bolts_and_the_straw(self):
        """The bridge's plates hum before their bolts, each throws the player back onto the straw before it,
        who waits there is safe, and who starts at the right moment gets over the next plate."""
        game = Game()
        game.enter("t")
        game.tick()
        plates, half = gen_rooms.BOLT_X, gen_rooms.BOLT_HALF
        hums, strikes = [[] for _ in plates], [[] for _ in plates]
        for frame in range(4 * gen_rooms.BOLT_ENDS):
            game.tick()
            for n in range(len(plates)):
                hums[n].append(gen_rooms.WARN + n not in game.hidden)
                strikes[n].append(gen_rooms.BOLT + n not in game.hidden)
        for n, x in enumerate(plates):
            blows = [w for w in game.winds if w[4] <= x < w[6]]
            self.assertGreaterEqual(len(blows), 3)
            self.assertEqual({b - a for a, b in zip([w[0] for w in blows], [w[0] for w in blows][1:])},
                             {gen_rooms.BOLT_ENDS})
            for begins, ends, dx, dz, x0, _, x1, _ in blows[1:-1]:
                at = begins - (game.frame - len(hums[n])) - 1
                self.assertTrue(strikes[n][at] and not strikes[n][at - 1], "the push comes with the bolt")
                self.assertTrue(all(hums[n][at - 20:at]), "a plate hums for a good while before its bolt")
                self.assertEqual((dz, x0, x1), (0, x - half, x + half))
                # From the plate's far edge the throw ends on the straw in the east of it, and not on the next plate.
                lands = [x0 + 0.1, x1 - 0.1]
                for _ in range(ends - begins):
                    lands = [v + dx if x0 <= v < x1 else v for v in lands]
                east = min((p for p in plates if p > x), default=80) - half
                self.assertTrue(all(x1 <= v < east for v in lands), (x, lands))
            # Running (1.7 a frame) from straw to straw takes less than the time between two bolts.
            self.assertLess((2 * half + 8) / 1.7, gen_rooms.BOLT_ENDS - gen_rooms.BOLT_THROWS)
        game.flags.add(gen_rooms.BEATEN["gold3"])       # its lightning goes with the kirin
        for _ in range(gen_rooms.BOLT_ENDS + 2):
            game.tick()
        before = len(game.winds)
        for _ in range(300):
            game.tick()
            self.looks_right(game)
        self.assertEqual(len(game.winds), before)

    def test_the_storm_flashes_softly_and_ends_with_the_twins(self):
        """Never more than two flashes close together, then a second and a half and more of dark (photosensitive
        players), and none after the storm broke."""
        for room in sorted(gen_rooms.STORMY):
            game = Game()
            game.enter(room)
            lit = []
            for _ in range(900):        # half a minute at the field's 30 frames a second
                game.tick()
                lit.append(gen_rooms.FLASH not in game.hidden)
            starts = [n for n in range(1, len(lit)) if lit[n] and not lit[n - 1]]
            self.assertGreater(len(starts), 4)
            for second in range(len(lit) - 30):
                self.assertLessEqual(sum(second <= n < second + 30 for n in starts), 2, room)
            self.assertTrue(all(c - b > 100 or b - a > 100 for a, b, c in zip(starts, starts[1:], starts[2:])), room)
            game = Game({gen_rooms.TWINS_FELL})
            game.enter(room)
            for _ in range(500):
                game.tick()
                self.assertIn(gen_rooms.FLASH, game.hidden)

    def test_a_rhythm_begins_anew_when_the_room_loads_in_the_middle_of_it(self):
        for room in ("k", "t", *sorted(gen_rooms.STORMY)):
            game = Game()
            game.enter(room)
            for _ in range(20):
                game.tick()
            self.assertIn(gen_rooms.BEAT, game.flags)
            game.enter(room)
            self.looks_right(game)
            self.assertTrue(game.waiting, f"362{room} stands still after it loads again")

    def test_every_room_is_the_mods_own(self):
        """No room's model file is a copy of the disc's any more, nor a patch of one."""
        self.assertEqual({*KEYS}, {*gen_rooms.OWN})
        there = os.listdir(os.path.join(gen_rooms.MOD, "files", "field"))
        self.assertEqual(sorted(name for name in there if name.endswith(".mld")),
                         [f"a362{letter}.mld" for letter in sorted(KEYS)] + ["isle362.mld"])
        self.assertEqual({name for name in there if not name.endswith(".mld")},
                         {name.split("/")[2] for name in FILES if name.startswith("files/field/")}
                         | {f"a362{letter}.ect" for letter in encounters.ROOMS})

    def test_the_random_battles_files(self):
        """The rates file is what the table says, and the floor is in the one zone it fills. A room without
        battles has neither."""
        for room in KEYS:
            with open(os.path.join(gen_rooms.MOD, "files", "field", f"a362{room}.mld"), "rb") as f:
                data = f.read()
            grounds = [ground.floor_of(data, record) for record in ground.records(data)]
            zones = {t.flags // 10 for floor in grounds if floor for t in floor.triangles if t.flags % 10 == 0}
            if room not in encounters.ROOMS:
                self.assertEqual(zones, {0}, f"362{room}")
                continue
            self.assertEqual(zones, {encounters.ZONE}, f"362{room}: build the room again (build_rooms.py)")
            with open(gen_rooms.rates_path(room), "rb") as f:
                data = f.read()
            self.assertEqual(data, encounters.rates(room), f"362{room}: run gen_rooms.py again")
            words = struct.unpack(f">{len(data) // 2}H", data)
            routes = [words[n:n + 66] for n in range(0, len(words), 66)]
            self.assertEqual((len(data), len(routes)), (0x420, 8))
            (_, choices), stage, rate = encounters.ROOMS[room]
            mine = routes.pop(encounters.ZONE - 1)
            self.assertEqual(mine[:2], (stage, rate))
            self.assertEqual([(mine[n], mine[n + 1]) for n in range(2, 66, 2) if mine[n + 1]], [*choices])
            for other in routes:
                self.assertEqual((other[:2], {*other[3::2]}), ((0, 0), {0}))

    def test_a_random_battle_ends_where_it_began(self):
        """The player stays on the spot, whatever way they had come by, and nothing in the room changes."""
        for room in encounters.ROOMS:
            game = Game()
            game.enter(room)
            self.assertFalse(game.stayed)
            self.assertIsNotNone(game.start)
            before = set(game.flags)
            game.random_battle()
            self.assertEqual((game.stayed, game.start, game.said), (True, None, []), f"362{room}")
            self.assertEqual(game.flags - {gen_rooms.BEAT}, before - {gen_rooms.BEAT})
            self.looks_right(game)
            game.enter(room)
            self.assertFalse(game.stayed)
            self.assertIsNotNone(game.start)

    def test_the_drum_stills_the_wind_and_frees_the_bridge(self):
        bridge = next(k for k, w in KEYS["k"].items() if w[0] == "shut")
        drum = next(k for k, w in KEYS["m"].items() if w[0] == "drum")
        game = Game()
        game.enter("k")
        self.assertEqual((game.touch(bridge), game.room), ([f"k{bridge}_shut"], "k"))
        game.enter("m")
        self.assertEqual(game.touch(drum, answer=1), [f"k{drum}"])
        self.assertNotIn(gen_rooms.DRUM, game.flags, "Not yet. beats the drum")
        self.assertEqual(game.touch(drum), [f"k{drum}", f"k{drum}_beaten"])
        self.assertEqual(game.touch(drum), [f"k{drum}_after"])
        self.looks_right(game)
        for room in sorted(gen_rooms.AIRY):
            game.enter(room)
            self.looks_right(game)
        game.enter("k")
        for _ in range(200):
            game.tick()
        self.assertEqual(game.winds, [])
        game.touch(bridge)
        self.assertEqual(game.room, "l")

    def test_the_gust_and_the_lull(self):
        """The wind blows in its rhythm, is seen before it pushes, and spares who stands behind a screen."""
        game = Game()
        game.enter("k")
        seen, blows = [], []
        for _ in range(3 * gen_rooms.GUST_ENDS + 20):
            game.tick()
            seen.append(gen_rooms.GUST not in game.hidden)
            blows.append([w[2:] for w in game.winds if w[0] <= game.frame < w[1]])
        first = seen.index(True), next(n for n, b in enumerate(blows) if b)
        self.assertGreaterEqual(first[1] - first[0], 8, "it pushes before it can be seen")
        self.assertTrue(all(s or not b for s, b in zip(seen, blows)), "it pushes and cannot be seen")
        lulls = [len(list(run)) for calm, run in itertools.groupby(blows, lambda b: not b) if calm]
        gusts = [len(list(run)) for calm, run in itertools.groupby(blows, lambda b: not b) if not calm]
        self.assertEqual({*gusts[:-1]}, {gen_rooms.GUST_ENDS - gen_rooms.GUST_BLOWS})
        self.assertGreaterEqual(len(gusts), 3)
        north, south = gen_rooms.GUST_Z
        for lull in lulls[1:-1]:
            self.assertGreater(lull * 1.7, 14 + 32 + 14,
                               "a lull is too short from one screen to the next, out and in")
            self.assertLess(lull * 1.7, south - north, "one lull is enough for the whole gallery")
        west, screens, east = gen_rooms.GUST_X
        boxes = blows[first[1]]

        def pushed(x, z):
            here = [b for b in boxes if b[2] <= x < b[4] and b[3] <= z < b[5]]
            self.assertLessEqual(len(here), 1, "pushed twice at once")
            return bool(here)

        for z in range(north + 1, south):
            self.assertTrue(pushed(screens - 6, z), z)
            lee = any(0 <= z - at < gen_rooms.GUST_LEE for at in gen_rooms.GUST_SCREENS)
            self.assertEqual(pushed(screens + 5, z), not lee, z)
        self.assertFalse(pushed(west + 8, south + 6), "it blows on who stands before the bridge")

    def test_a_note_that_changes_with_a_flag(self):
        for room, keys in KEYS.items():
            for key, what in keys.items():
                if what[0] == "note" and len(what) > 2:
                    game = Game()
                    game.enter(room)
                    self.assertEqual(game.touch(key), [f"k{key}"])
                    game.flags.add(what[3] if len(what) > 3 else gen_rooms.TWINS_FELL)
                    self.assertEqual(game.touch(key), [f"k{key}_after"])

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
                if came == "sky":       # from the world map: no door of the mod's leads here
                    self.assertEqual((room, start), ("a", first))
                    continue
                game = Game({f for f, _ in gen_rooms.SCALES.values()}
                            | {gen_rooms.LIFT, *gen_rooms.YEAR, gen_rooms.DRUM, gen_rooms.TWINS_FELL})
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

    def test_the_arrival_shows_the_storm_once_and_gives_the_camera_back(self):
        told = [line for line in SCRIPTS["a"]["loop"] if line.startswith(("camera", "say", "clear(flags.f043F"))]
        self.assertEqual([line.split("(")[0] for line in told],
                         ["camera_pose_from_live", "camera_path_targets", "say", "camera_path_targets",
                          "camera_effect_end", "clear"])
        looked, commands = [], Game.command

        def command(game, line, answer):
            looked.append(line.split("(")[0])
            return commands(game, line, answer)

        game = Game()
        with mock.patch.object(Game, "command", command):
            for times in (1, 1):
                game.enter("a")
                self.assertEqual(looked.count("camera_effect_end"), times)
                self.assertIn(gen_rooms.FLASH, game.hidden)
        for letter, script in SCRIPTS.items():
            others = [line for lines in script.values() for line in lines if line.startswith("camera_path")]
            self.assertEqual(len(others), 2 if letter == "a" else 0, letter)

    def test_the_round_stones_join_the_dock_and_the_summit(self):
        game = Game()
        game.enter("a")
        self.assertEqual((game.touch(4602), game.room), (["k4602_shut"], "a"))
        game.flags.add(gen_rooms.TWINS_FELL)
        self.assertEqual((game.touch(4602, answer=1), game.room), (["k4602"], "a"))
        for key, room in ((4602, "z"), (4605, "a"), (4602, "z")):
            game.touch(key)
            self.assertEqual(game.room, room)
        self.assertEqual(game.start, gen_rooms.OWN["z"]["ways"]["a"][0])

    def test_the_summit_after_the_twins(self):
        game = Game()
        game.enter("z")
        self.assertIn("entry", game.said)
        before = [game.touch(4601), game.touch(4604)]
        self.assertEqual((game.touch(4605), game.room), (["k4605_shut"], "z"))
        game.touch(4600)
        self.assertEqual(game.fight(), gen_rooms.TWINS_FIGHT)
        self.assertEqual(game.said, ["k4600_won", "k4600_breaks"])
        self.assertEqual(game.touch(4600), ["k4600_after"])
        self.assertEqual((before, game.touch(4604)), ([["k4601"], ["k4604"]], ["k4604_after"]))
        # the clear sky is there before the storm's is taken away, and one flash covers the change
        changes = [line for line in SCRIPTS["z"]["loop"] if line.startswith("object_shown")]
        clear, storm = (changes.index(f"object_shown({key}, {on})")
                        for key, on in ((gen_rooms.CLEAR_SKY, 1), (gen_rooms.STORM_SKY, 0)))
        self.assertLess(clear, storm)
        lit = [n for n, line in enumerate(changes) if line.startswith(f"object_shown({gen_rooms.FLASH},")]
        self.assertEqual(len(lit), 2)
        self.assertTrue(lit[0] < clear < storm < lit[1])

        # the altar teaches Aika the Dragon Pearl once the twins fell, and says so once
        self.assertEqual(game.learned, [], "the move is learned before the twins fall")
        self.assertNotIn(gen_rooms.PEARL_TAKEN, game.flags)
        move = ("party.aika", str(gen_rooms.PEARL_MOVE))
        self.assertEqual((game.touch(4601), game.learned), (["k4601_awake", "k4601_learned"], [move]))
        self.assertIn(gen_rooms.PEARL_TAKEN, game.flags)
        self.assertEqual((game.touch(4601), game.learned), (["k4601_after"], [move, move]))
        # the round stone leads home
        self.assertEqual((game.touch(4605, answer=1), game.room), (["k4605"], "z"))
        self.assertEqual((game.touch(4605)[:1], game.room), (["k4605"], "a"))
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
