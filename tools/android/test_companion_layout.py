"""The second screen's blocks are laid out twice: in companion.c and companion_book.h, and as offsets in
CompanionState.java. These work out the C side's from its structures and hold the Java side's to them, so that
neither can move alone (docs/companion.md, "How it works")."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
C = ROOT / "src/features/companion"
JAVA = ROOT / "platforms/android/app/src/main/java/io/github/itsendymion/skieseternal/CompanionState.java"
SIZES = {"char": 1, "unsigned char": 1, "int8_t": 1, "uint8_t": 1, "int16_t": 2, "int32_t": 4, "uint32_t": 4,
         "float": 4}

# The Java constants of each structure, by the C field's name; most are the field's name in capitals.
SNAPSHOT = """seq frame kind route letter gold spirit spirit_max enemy_count place pictures party enemies deck
    fast_speed ship_hp ship_hp_max enemy_ship_hp enemy_ship_hp_max map map_x map_y map_story play_time round
    altitude book places_found field_map field_flags field_x field_y field_dx field_dy field_tx field_ty explored notes details
    enemies_defeated title chams abirik_chams discoveries discoveries_all crew"""
FIELDS = {
    "SkiesCompanionSnapshot": {name: name.upper() for name in SNAPSHOT.split()},
    "CompanionMember": {name: name.upper() for name in "hp hp_max mp mp_max level character status".split()},
    "CompanionEnemy": {name: "ENEMY_" + name.upper() for name in "elements picture hp hp_max status present".split()},
    "CompanionDetail": {name: name.upper()
                        for name in "exp exp_next stats weapon armor accessory weapon_element".split()},
    "CompanionBook": {"count": "BOOK_COUNT", "item_count": "BOOK_ITEM_COUNT", "regions": "BOOK_REGIONS",
                      "places": "BOOK_PLACES", "crew": "BOOK_CREW", "items": "BOOK_ITEMS"},
    "CompanionItem": {name: "ITEM_" + name.upper() for name in "kind in_use name text".split()},
}
WHOLE = {"SkiesCompanionSnapshot": "SIZE", "CompanionMember": "MEMBER_SIZE", "CompanionEnemy": "ENEMY_SIZE",
         "CompanionNote": "NOTE_SIZE", "CompanionDetail": "DETAIL_SIZE", "CompanionBook": "BOOK_SIZE",
         "CompanionItem": "ITEM_SIZE"}


def value(text, names):
    """A sum of products of numbers and names, as both sides write their sizes."""
    text = re.sub(r"\b(0x[0-9A-Fa-f]+|\d+)[uU]\b", r"\1", text)
    text = re.sub(r"0x[0-9A-Fa-f]+", lambda m: str(int(m[0], 16)), text)
    text = re.sub(r"[A-Za-z_]\w*", lambda m: str(names[m[0]]), text)
    if not re.fullmatch(r"[\d\s+*/<()-]+", text):
        raise ValueError(text)
    return eval(text.replace("/", "//"), {"__builtins__": {}})


def c_side():
    text = "\n".join((C / name).read_text(encoding="utf-8") for name in ("companion_book.h", "companion.c"))
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    names = {}
    for name, given in re.findall(r"#define (\w+) (\w+)[ \t]*$", text, re.M):
        try:
            names[name] = value(given, names)
        except (KeyError, ValueError):
            pass
    places = (ROOT / "src/features/scripting/mod_places.h").read_text(encoding="utf-8")
    names["SKIES_MOD_NOTES_SHOWN"] = int(re.search(r"SKIES_MOD_NOTES_SHOWN\W+(\d+)", places)[1])
    for body in re.findall(r"\benum \{(.*?)\}", text, re.S):
        for name, given in re.findall(r"(\w+) = ([^,}]+)", body):
            names[name] = value(given.strip(), names)
    structs = {}
    for name, body in re.findall(r"typedef struct (\w+) \{(.*?)\} \1;", text, re.S):
        if name not in WHOLE:
            continue
        at, align, fields = 0, 1, {}
        for kind, field, dims in re.findall(r"([\w ]+?)\s+(\w+)((?:\[\w+\])*);", body):
            kind = kind.strip()
            size, own = structs[kind][:2] if kind in structs else (SIZES[kind], SIZES[kind])
            at += -at % own
            count = 1
            for dim in re.findall(r"\[(\w+)\]", dims):
                count *= value(dim, names)
            fields[field] = (at, size * count)
            at += size * count
            align = max(align, own)
        structs[name] = (at + -at % align, align, fields)
    return structs, names


def java_side():
    text = re.sub(r"/\*.*?\*/|//[^\n]*", "", JAVA.read_text(encoding="utf-8"), flags=re.S)
    names = {}
    for line in re.findall(r"static final int ([^;]+);", text):
        for name, given in re.findall(r"(\w+) = ([^,]+)", line):
            names[name] = value(given, names)
    return names


class Layout(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.structs, cls.c = c_side()
        cls.java = java_side()

    def test_every_field_is_where_the_game_writes_it(self):
        for struct, fields in FIELDS.items():
            for field, name in fields.items():
                with self.subTest(struct=struct, field=field):
                    self.assertEqual(self.java[name], self.structs[struct][2][field][0])

    def test_the_sizes(self):
        self.assertEqual(set(self.structs), set(WHOLE))
        for struct, name in WHOLE.items():
            with self.subTest(struct=struct):
                self.assertEqual(self.java[name], self.structs[struct][0])
        lengths = {"NAME": ("CompanionMember", "name"), "PLACE_LENGTH": ("SkiesCompanionSnapshot", "place"),
                   "GEAR_LENGTH": ("CompanionDetail", "weapon"), "ITEM_TEXT_LENGTH": ("CompanionItem", "text")}
        for name, (struct, field) in lengths.items():
            with self.subTest(name=name):
                self.assertEqual(self.java[name], self.structs[struct][2][field][1])

    def test_the_mark_the_version_and_the_counts(self):
        same = {"MAGIC": "SKIES_COMPANION_MAGIC", "VERSION": "SKIES_COMPANION_VERSION",
                "REGIONS": "COMPANION_REGIONS", "PLACE_COUNT": "COMPANION_PLACES", "CREW_COUNT": "COMPANION_CREW",
                "ITEM_MAX": "COMPANION_ITEMS",
                "NOTE_COUNT": "SKIES_MOD_NOTES_SHOWN", "NOTE_HEADING": "NOTE_HEADING", "NOTE_DONE": "NOTE_DONE"}
        flags = "DECK_|COMMAND_|FIELD_(PLAYER|FACING|TARGET)$"
        same.update({name: name for name in self.java if re.match(flags, name)})
        same.update({name: "COMPANION" + name[4:] for name in self.java if name.startswith("KIND_")})
        self.assertGreaterEqual(len(same), 9 + 6 + 3 + 3 + 7)
        for java, c in same.items():
            with self.subTest(name=java):
                self.assertEqual(self.java[java], self.c[c])


if __name__ == "__main__":
    unittest.main()
