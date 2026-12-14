"""Tests for disc_mod.py on made-up files (no disc data): a made-up disc and a made-up mod
of it, compared, and the patches it writes. Programs go through enemy_ai_lua when the
units-only build has it, and are left out otherwise."""

import os
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TOOL = ROOT / "build" / "units-only" / "enemy_ai_lua"
sys.path.insert(0, str(HERE))

import disc_mod  # noqa: E402

FF = b"\xff"


def record(hp=100, will=10, drop_item=-1, program=None, element=4):
    """A made-up 0x20C-byte enemy record, big-endian."""
    r = bytearray(FF * disc_mod.RECORD)
    r[0:21] = b"TEST\0" + FF * 16
    r[21], r[22], r[23] = 1, 1, element
    struct.pack_into(">hhHH", r, 0x1A, 0, 1, 5, 7)
    struct.pack_into(">i", r, 0x24, hp)
    struct.pack_into(">f", r, 0x28, 1.0)
    struct.pack_into(">6h", r, 0x2C, *([10] * 6))
    struct.pack_into(">16h", r, 0x38, *([10] * 16))
    r[0x58:0x5B] = b"\xff\xff\xff"
    struct.pack_into(">5h", r, 0x5C, 20, will, 12, 10, 15)
    struct.pack_into(">6h", r, 0x66, 40, 30, 30, 95, 15, 0)
    struct.pack_into(">3h", r, 0x72, 100 if drop_item >= 0 else -1, 1 if drop_item >= 0 else -1, drop_item)
    steps = program or [(1, 550, 2)]
    values = [0xFFFF] * 193
    for i, step in enumerate(steps):
        values[i * 3:i * 3 + 3] = [v & 0xFFFF for v in step]
    struct.pack_into(">193H", r, 0x8A, *values)
    return bytes(r)


def with_table(count, at, records, rows=None):
    """An {id, offset} table of `count` entries, FF up to `at`, `rows` there (offset: bytes),
    then the records, numbered from 0."""
    out = bytearray(FF * at)
    for offset, row in (rows or {}).items():
        out[offset:offset + len(row)] = row
    for i, rec in enumerate(records):
        struct.pack_into(">iI", out, i * 8, i, len(out))
        out += rec
    return bytes(out)


def enp(records, formations):
    rows = {disc_mod.FORMATION_OFFSET + 10 * n: bytes(f) + FF * (10 - len(f)) for n, f in enumerate(formations)}
    return with_table(disc_mod.ENCOUNTER_ENTRIES, disc_mod.FORMATION_OFFSET + 10 * len(formations), records, rows)


def archive(members):
    """The world map's archive of .enp blocks: {name: block}."""
    head = bytearray(8 + 0x20 * len(members))
    struct.pack_into(">HHHH", head, 0, 0, 0xFFFF, len(members), 0xFFFF)
    body = b""
    for i, (name, block) in enumerate(members.items()):
        entry = 8 + 0x20 * i
        head[entry:entry + len(name)] = name.encode()
        struct.pack_into(">II", head, entry + 0x14, len(head) + len(body), len(block))
        body += block
    return bytes(head) + body


def evp(records, rows):
    at = {disc_mod.EVENT_OFFSET + 37 * n: row for n, row in rows.items()}
    return with_table(disc_mod.EVENT_ENTRIES, disc_mod.EVENT_OFFSET + 256 * 37, records, at)


TEXTS = 0x802F7400  # where the made-up executable keeps its descriptions


def code_sections(rules):
    """Made-up code for the rules' places: (address, bytes) sections, with the console's
    values (rules None) or the rules' ({rule: value})."""
    r = rules or {"blue_rogues_power": 10, "prophecy_power": 100, "shop_hold_limit": 99}
    battle = bytearray(0x5A4)
    struct.pack_into(">I", battle, 0x40, 0x1C000000 | r["blue_rogues_power"])              # mulli r0,r0,10
    struct.pack_into(">I", battle, 0x1B0 + 0x40, 0x1C000000 | r["blue_rogues_power"])
    struct.pack_into(">I", battle, 0x1B0 + 0x80, 0x1CA00000 | r["prophecy_power"])         # mulli r5,r0,100
    shop = bytearray(0x40C)
    struct.pack_into(">I", shop, 0x40, 0x2C030000 | r["shop_hold_limit"])                  # cmpwi r3,99
    struct.pack_into(">I", shop, 0x44, 0x40800008 if rules else 0x40820008)                # bge / bne
    struct.pack_into(">I", shop, 0x2AC + 0x20, 0x28030000 | r["shop_hold_limit"])          # cmplwi r3,99
    constants = bytearray(0x10)
    struct.pack_into(">f", constants, 8, 0.025 if rules else 0.5)
    return [(0x8006AE20, bytes(battle)), (0x801AB580, bytes(shop)), (0x80349000, bytes(constants))]


def dol(ships, records=None, code=0, first_spell_text=b"Old", rules=None):
    """A made-up executable: one data section holding every table of the executable, the
    enemy ships' records and `records` ({table: {index: bytes}}) in place, after 16 bytes
    no table covers, the last of them `code`; then the description lists, every record's
    text "Same" but the first spell's, 16 bytes later."""
    tables = [disc_mod.LAYOUTS[t] for t in disc_mod.FILE_TABLES if disc_mod.LAYOUTS[t].get("source") == "dol"]
    first = min(int(t["address"], 16) for t in tables)
    end = TEXTS + 0x40
    data = bytearray(end - first)
    for table, rows in dict(records or {}, enemy_ships={0: ships}).items():
        t = disc_mod.LAYOUTS[table]
        for i, row in rows.items():
            at = int(t["address"], 16) - first + i * t["record_size"]
            data[at:at + len(row)] = row
    for t in tables:
        for d in t.get("texts", []):
            for i in range(t["count"]):
                text = TEXTS + 0x10 if (t["name"], d["field"], i) == ("spells", "description", 0) else TEXTS
                struct.pack_into(">I", data, int(d["address"], 16) + 4 * (d["first"] + i) - first, text)
    data[TEXTS - first:TEXTS - first + 4] = b"Same"
    data[TEXTS + 0x10 - first:TEXTS + 0x10 - first + len(first_spell_text)] = first_spell_text
    head = bytearray(0x100)
    struct.pack_into(">I", head, 0x1C, 0x100)               # data section 0's offset
    struct.pack_into(">I", head, 0x64, first - 0x10)        # its address
    struct.pack_into(">I", head, 0xAC, len(data) + 0x10)    # its size
    body = bytes([0] * 15 + [code]) + bytes(data)
    for n, (address, section) in enumerate(code_sections(rules)):
        # Text sections 0 and 1, then data section 1.
        slot = n if n < 2 else 7 + 1
        struct.pack_into(">I", head, 4 * slot, 0x100 + len(body))
        struct.pack_into(">I", head, 0x48 + 4 * slot, address)
        struct.pack_into(">I", head, 0x90 + 4 * slot, len(section))
        body += section
    return bytes(head) + body


def spell(power):
    """A made-up magic record (the spells' shared layout): only a value at +0x18 set."""
    r = bytearray(disc_mod.LAYOUTS["spells"]["record_size"])
    r[0:5] = b"PYRI\0"
    struct.pack_into(">h", r, 0x18, power)
    return bytes(r)


def shop(title, first_item):
    r = bytearray(disc_mod.LAYOUTS["shops"]["record_size"])
    struct.pack_into(">I", r, 4, title)
    struct.pack_into(">48h", r, 8, first_item, *([-1] * 47))
    return bytes(r)


def tec(plays):
    """A made-up ship battle rule file: one turn of four always-rules, each play
    {kind, unit} (kind 0 a cannon, 3 a guard)."""
    out = b""
    for kind, unit in plays:
        play = (kind, unit if kind == 0 else -1, -1, 0)
        out += struct.pack(">10h", -1, 0, *play, *play)
    return out + struct.pack(">2h", -2, -2)


def first_lmt(curve_first):
    """A made-up battle/first.lmt: the experience curve's first value set."""
    t = disc_mod.LAYOUTS["experience"]
    data = bytearray(t["file_size"])
    struct.pack_into(">i", data, int(t["address"], 16), curve_first)
    return bytes(data)


def ship(hp, name=b"SHIP", speed=15):
    r = bytearray(disc_mod.LAYOUTS["enemy_ships"]["record_size"])
    r[0:20] = name.ljust(20, b"\0")
    struct.pack_into(">i", r, 20, hp)
    struct.pack_into(">6h", r, 24, 10, 11, 12, 13, 14, speed)
    struct.pack_into(">4hh", r, 48, 1, 100, 0, 90, 0)
    for k in range(1, 4):
        struct.pack_into(">5h", r, 48 + 10 * k, -1, -1, -1, -1, -1)
    struct.pack_into(">ii", r, 100, 50, 60)
    for k in range(3):
        struct.pack_into(">hh", r, 108 + 4 * k, -1, -1)
    return bytes(r)


def write(root, relative, data):
    path = os.path.join(root, relative)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


class DiscModTest(unittest.TestCase):
    def test_a_made_up_mod(self):
        with tempfile.TemporaryDirectory() as tmp:
            retail, mod, names, out = (os.path.join(tmp, n) for n in ("retail", "mod", "names", "out"))
            shared = [(0, 25, 3), (1, 551, 0xFF), (1, 550, 2)]  # chance(51): attack, else guard
            boss = [(1, 550, 2)]
            write(retail, "battle/ecinit001.dat", record(program=shared))
            write(retail, "battle/ecinit002.dat", record(hp=200, program=shared))
            write(retail, "battle/ebinit003.dat", record(hp=70))
            write(retail, "battle/epevent.evp", evp([record(hp=50, program=boss)], {3: bytes([2]) + FF * 36}))
            write(retail, "field/a001a_ep.enp", enp([record(hp=50, program=boss)], [[1, 0, 0, 255]]))
            # The world map: two blocks with the same enemy and formation; the mod changes
            # block 2's alone. And two field maps holding one enemy alike, changed apart.
            world = {"w1": enp([record(hp=40)], [[1, 0, 0, 255]]), "w2": enp([record(hp=40)], [[1, 0, 0, 255]])}
            write(retail, "field/a099a_ep.enp", archive(world))
            write(retail, "battle/ecinit010.dat", record(hp=60))
            write(retail, "battle/ecinit011.dat", record(hp=60))
            write(retail, "field/a003a_ep.enp", enp([record(hp=30)], [[0, 255]]))
            write(retail, "field/a004a_ep.enp", enp([record(hp=30)], [[0, 255]]))
            write(retail, "sys/main.dol", dol(ship(1000) + ship(2000, b"OTHER"),
                                              {"spells": {0: spell(10)}, "shops": {0: shop(0x80001000, 7)}}))
            write(retail, "battle/first.lmt", first_lmt(100))
            write(retail, "field/r001.tec", tec([(0, 1), (0, 2), (0, 3), (0, 1)]))
            write(retail, "field/r002.tec", b"rules")
            # Enemy 1 of a002a_ep is a byte copy of enemy 0 (Hard Mode's a131c_ep 78 and 119).
            write(retail, "field/a002a_ep.enp", enp([record(hp=60, program=boss)] * 2, [[0, 255]]))
            # The mod: ecinit001 gets its own program, more HP and a drop; epevent's enemy
            # (the same bytes as the field map's) gets more HP; a formation and a row change;
            # the second ship doubles its HP.
            write(mod, "battle/ecinit001.dat", record(hp=300, will=20, drop_item=7, program=[(1, 551, 0xFF)]))
            write(mod, "battle/epevent.evp", evp([record(hp=90, program=boss)], {3: bytes([2, 5]) + FF * 35}))
            write(mod, "field/a001a_ep.enp", enp([record(hp=50, program=boss)], [[1, 0, 0, 0, 255]]))
            write(mod, "sys/main.dol", dol(ship(1000) + ship(4000, b"OTHER", speed=30),
                                           {"spells": {0: spell(14)}, "shops": {0: shop(0x80002000, 7)},
                                            "weapons": {1: b"Blade"}, "armor": {0: b"Cap"},
                                            "levels": {0: bytes([0, 0, 3, 0xFC])}}, code=1,
                                           rules={"blue_rogues_power": 3, "prophecy_power": 30, "shop_hold_limit": 10}, first_spell_text=b"New \"text\"\x81")
                  + bytes(64))  # padded at its end, as Encore's is

            write(mod, "battle/first.lmt", first_lmt(120))
            write(mod, "field/a099a_ep.enp", archive({"w1": world["w1"],
                                                      "w2": enp([record(hp=45)], [[1, 0, 0, 0, 255]])}))
            write(mod, "battle/ecinit010.dat", record(hp=61))
            write(mod, "battle/ecinit011.dat", record(hp=62))
            write(mod, "field/a003a_ep.enp", enp([record(hp=31)], [[0, 255]]))
            write(mod, "field/a004a_ep.enp", enp([record(hp=32)], [[0, 255]]))
            write(mod, "field/r001.tec", tec([(0, 3), (0, 3), (3, 0), (0, 1)]))
            write(mod, "field/r002.tec", b"rules")
            write(mod, "field/r003b.tec", b"new")
            write(mod, "bchara/mg038.mld", b"model")
            write(mod, "field/a002a_ep.enp", enp([record(hp=65, program=boss)] * 2, [[0, 255]]))
            # ebinit003 comes a byte short, as Hard Mode 1.0's ebinit008 does.
            write(mod, "battle/ebinit003.dat", record(hp=75)[:-1])
            write(names, "names/items.lua", b"return {\n  moonberry = 7,\n}\n")
            write(names, "names/enemy_ships.lua", b"return {\n  ship = 0,\n  other = 1,\n}\n")
            # The disc's battle folder is a link, as in the decomp's orig/GEAE8P.
            os.rename(os.path.join(retail, "battle"), os.path.join(tmp, "battle"))
            os.symlink(os.path.join(tmp, "battle"), os.path.join(retail, "battle"))
            args = [sys.executable, str(HERE / "disc_mod.py"), "--retail", retail, "--mod", mod, "--names", names,
                    "--out", out, "--title", "Test", "--tables", "all"]
            if not TOOL.exists():
                self.skipTest("build/units-only/enemy_ai_lua is not built")
            run = subprocess.run(args + ["--tool", str(TOOL)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stderr + run.stdout)
            enemies = Path(out, "enemies.lua").read_text()
            self.assertIn("patch.enemy(files.battle.ecinit001, 1, {", enemies)
            self.assertIn("hp = 300,", enemies)
            self.assertIn("stats = { [2] = 20 },  -- will", enemies)
            self.assertIn("drops = { [1] = { chance = 100, count = 1, item = items.moonberry } },", enemies)
            # ecinit002 shares the program and keeps it: own_ai for ecinit001 alone.
            self.assertIn("own_ai = function(self, battle, party, enemies)", enemies)
            self.assertIn("patch.enemy(files.battle.epevent, 0, {", enemies)
            self.assertIn("hp = 90,", enemies)
            self.assertNotIn("a001a_ep", enemies)
            # The world map's second block alone, its enemy and its formation.
            self.assertIn("patch.enemy(files.field.a099a_ep, 0, {\n  stats = {\n    hp = 45,\n  },\n}, "
                          "{ block = 2 })", enemies)
            # Two maps' copies of one enemy, changed apart: each patch for its own map.
            self.assertIn("patch.enemy(files.field.a003a_ep, 0, {\n  stats = {\n    hp = 31,\n  },\n}, "
                          "{ here = true })", enemies)
            self.assertIn("hp = 32,\n  },\n}, { here = true })", enemies)
            # And two battle files' copies, each patch for its own file.
            self.assertIn("patch.enemy(files.battle.ecinit010, 10, {\n  stats = {\n    hp = 61,\n  },\n}, "
                          "{ here = true })", enemies)
            # --extract-scripts lists the copy under its first id only; that patch reaches both.
            self.assertIn("patch.enemy(files.field.a002a_ep, 0, {", enemies)
            self.assertNotIn("patch.enemy(files.field.a002a_ep, 1, {", enemies)
            formations = Path(out, "formations.lua").read_text()
            self.assertIn("patch.formations(files.field.a001a_ep, {\n  [0] = { enemies = { 0, 0 }, },", formations)
            self.assertIn("patch.formations(files.field.a099a_ep, {\n  [0] = { enemies = { 0, 0 }, },\n}, "
                          "{ block = 2 })", formations)
            rows = Path(out, "story_battles.lua").read_text()
            self.assertIn("[3] = { slots = { [1] = { kind = 5 } }, }", rows)
            ships = Path(out, "tables", "enemy_ships.lua").read_text()
            self.assertIn("[enemy_ships.other] = {\n      hp = 4000,", ships)
            self.assertNotIn("enemy_ships.ship]", ships)
            # A ship's sixth stat, with no enemy stat names beside it.
            self.assertIn("stats = { [6] = 30 },\n", ships)
            self.assertIn("patch.enemy(files.battle.ebinit003, 131, {", enemies)
            self.assertIn("hp = 75,", enemies)
            unconverted = Path(out, "UNCONVERTED.txt").read_text()
            # The spells take the shared magic layout's fields; first.lmt is a table file.
            self.assertIn("[0] = {\n      sp = 14,", Path(out, "tables", "spells.lua").read_text())
            # A description rewritten in place, and a renamed weapon.
            self.assertIn('      description = "New \\"text\\"\\x81",\n', Path(out, "tables", "spells.lua").read_text())
            self.assertIn('      name = "Blade",\n', Path(out, "tables", "weapons.lua").read_text())
            # The numbers the port's rules name, from the mod's code and constants.
            self.assertIn("rules {\n  blue_rogues_power = 3,\n  encounter_scale = 0.025,\n  prophecy_power = 30,\n"
                          "  shop_hold_limit = 10,\n}\n", Path(out, "rules.lua").read_text())
            # Armor is keyed by item id (80 on); a level's pair is a list.
            self.assertIn('    [80] = {\n      name = "Cap",\n', Path(out, "tables", "armor.lua").read_text())
            self.assertIn("levels = { [2] = { 3, -4 } },", Path(out, "tables", "levels.lua").read_text())
            self.assertIn("experience = {", Path(out, "tables", "experience.lua").read_text())
            # A shop's title pointer is reported, its stock unchanged so the shop is not written.
            self.assertIn("shops 0: its title points elsewhere in the mod's executable; not converted", unconverted)
            self.assertFalse(Path(out, "tables", "shops.lua").exists())
            self.assertIn("the executable: 1 bytes outside the tables compared differ", unconverted)
            self.assertIn("bchara/*.mld: 1 new; this tool does not convert these", unconverted)
            self.assertIn("field/*.tec: 1 new; this tool does not convert these", unconverted)
            # The changed rule file: the mod's turns under your disc's fingerprint.
            ship_lua = Path(out, "ships", "r001.lua").read_text()
            self.assertIn(f"program = 0x{disc_mod.fnv64(tec([(0, 1), (0, 2), (0, 3), (0, 1)])):016X}", ship_lua)
            self.assertIn("cannon(3),\n      cannon(3),\n      guard(),\n      cannon(1),", ship_lua)
            self.assertFalse(Path(out, "ships", "r002.lua").exists())
            self.assertIn("battle/ebinit003.dat: the mod's file is 523 bytes", unconverted)
            if os.environ.get("VERBOSE"):
                for name in ("enemies.lua", "formations.lua", "story_battles.lua", "tables/enemy_ships.lua"):
                    print(Path(out, name).read_text())


if __name__ == "__main__":
    unittest.main()
