"""The name tags of the pagoda's own fighters.

The battle has no letters for an enemy's name: it cuts the name out of a picture in the enemy's own model
file, the first of its record's list that is named ts... (battle_member_find_secondary_texture), 64 by 64 in
the chip's rgb5a3. The name lies in its rows 32 to 47 and goes on in the left half of rows 48 to 63
(status_window_draw_number_strip); the disc's tags have a portrait above it, which nothing of the battle
draws for an enemy. Without a tag an enemy has no window at all: no name, and no line of health.

The letters are Fredoka SemiBold (assets/launcher, SIL Open Font License) as it was drawn once, a digit for
how much of a point the letter covers, so that the same file comes out on every computer.
"""

import sys
from pathlib import Path

import numpy as np

PEARL = Path(__file__).resolve().parent.parent / "dragon_pearl"
if str(PEARL) not in sys.path:
    sys.path.insert(0, str(PEARL))
from pearl_file import Picture      # noqa: E402

WHITE, EDGE = (255, 255, 255), (28, 22, 46)
NAMES = {
    "gold": """
.........1..ce4..................................
...ce4..5fb.ef6..................................
...ff6.4ffe.461..................................
...ff64ffe3......................................
...ffaefe2..ce3.ce5bed6..ce8de95e7...7e5.be3..4ec
...ffffd2...ff6.fffffff5.fffffe9ff2.1ef9.ff6..6ff
...ffff4....ff6.fff88ffc.ffd7952efc.6ff3.ff6..6ff
...ffffd2...ff6.ff8..8fe.ff7....6ff7dfb..ff6..6ff
...ff9efe3..ff6.ff6..6ff.ff6.....bffff4..ff8..8ff
...ff63efe3.ff6.ff6..6ff.ff6.....2effd...bfe88fff
...ff6.4ffe1ff6.ff6..6ff.ff6......9ff6...3fffffff
...ce4..4fc.cf4.ce4..4ec.cf4......afe1....3cfc7ec
.........1.......................1ff8............
.................................8ff1............
.................................cf9.............
.................................282.............
""",
    "silver": """
..............ce4..................................
.....29dfeb5..ef6..................................
....5effffff8.461..................................
...2fff978be5......................................
...afe3.......ce3.ce5bed6..ce8de95e7...7e5.be3..4ec
...ef9..dfffc.ff6.fffffff5.fffffe9ff2.1ef9.ff6..6ff
...ff7.1fffff.ff6.fff88ffc.ffd7952efc.6ff3.ff6..6ff
...df9..56aff.ff6.ff8..8fe.ff7....6ff7dfb..ff6..6ff
...9ff4...6ff.ff6.ff6..6ff.ff6.....bffff4..ff8..8ff
...2effa77cff.ff6.ff6..6ff.ff6.....2effd...bfe88fff
....4effffffa.ff6.ff6..6ff.ff6......9ff6...3fffffff
.....29dfeb6..cf4.ce4..4ec.cf4......afe1....3cfc7ec
...................................1ff8............
...................................8ff1............
...................................cf9.............
...................................282.............
""",
    "ikazuchi": """
.......be3.......................................be3......ce4
...ce3.ff6.......................................ff6......ef6
...ff6.ff6.......................................ff6......461
...ff6.ff6.......................................ff6.........
...ff6.ff61ac1.2bed7ec..cfffffb.be3..4ec..2aeeb2.ff9cec4..ce3
...ff6.ff7cff52effffff..efffffe.ff6..6ff.2effffe.fffffff3.ff6
...ff6.fffffa.aff99fff..467eff4.ff6..6ff.aff98ea.fff88ffb.ff6
...ff6.ffff9..ef9..9ff...1bff5..ff6..6ff.ef9.....ff8..8fe.ff6
...ff6.ffffd2.ef9..8ff..2cff5...ff8..8ff.ef9.....ff6..6ff.ff6
...ff6.ffcffe5aff98fff.3dffc664.bfe88fff.aff98ea.ff6..6ff.ff6
...ff6.ff65eff2effffff.dffffffe.3fffffff.2effffe.ff6..6ff.ff6
...ce3.ce3.3d9.2bfd8ec.affffffc..3cfc7ec..2aeeb3.ce3..4ec.cf4
.............................................................
.............................................................
.............................................................
.............................................................
""",
    "utsusemi": """
..................................................................
..............................................................ce2.
...ce2...2ec..56..............................................ef3.
...ff4...4ff..ff4.............................................45..
...ff4...4ff..ff4.................................................
...ff4...4ff5fffff53bee8..ce2..ce2.3bee8..3aeeb3..ce7ec27ec3..ce2.
...ff4...4ff7fffff7dffff7.ff4..ff4.dffff73effffe2.fffffefffc..ff4.
...ff4...4ff16ffa61ef89e3.ff4..ff4.ef89e3bfd77ef7.ffcaffcaff2.ff4.
...ef6...5fe..ff4..7fa62..ff4..ff4.7fa62.effffff4.ff51ff51ff4.ff4.
...bfa...afb..ff4..226bf6.ef5.1ff4.226bf6ef93331..ff4.ff4.ff4.ff4.
...6ffa7aff6..efa41ed89fe.cfd7cff41ed89feaff97b9..ff4.ff4.ff4.ff4.
....bfffffb...bfff2fffffc.4ffffff42fffffc3fffffe..ff4.ff4.ff4.ff4.
.....7dfd8....2bec.4beea2..5de8ce2.4beea2.4befc5..ce2.ce2.ce2.ce2.
..................................................................
..................................................................
..................................................................
""",
    "hayate": """
.............................................................
....bf5....bf5...............................bf5.............
....ff8....ff8...............................ff8.............
....ff8....ff8...............................ff8.............
....ff8....ff8..19ee8af7d8...1db1..19ee8af54fffffb..18dfe91..
....fffbbbbff8..cffffffdff3..8ff3..cffffff87ffffff.1cfffffc..
....fffffffff8.8ffecfffaffc..efc..8ffecfff83bfffb7.8ffebeff5.
....fffffffff8.dfd1.6ff89ff75ff6..dfd1.6ff8..ff8...dfd1.3ff7.
....ff8....ff8.ff9..1ff81dfedfe1..ff9..1ff8..ff8...fffffffe3.
....ff8....ff8.dfd1.5ff8.5ffff9...dfd1.5ff8..ff9...dfe33331..
....ff8....ff8.7ffecfff8..bfff2...7ffecfff8..dfea2.8ffebcfa..
....ff8....ff8..dffffff8..3ffb.....dffffff8..9fff7.1dfffffe..
....bf5....bf5..19ee9af5..7ff5.....19ee9af5..1aef4..19dfeb4..
..........................dfd................................
.........................5ff7................................
.........................aff1................................
""",
    "shirasagi": """
.............bf5.......bf5............................................bf5.
.....5ceeb4..ff8.......ff8............................................ff8.
....6ffffff4.ff8.......7a3............................................7a3.
....dffcdff8.ff8..........................................................
....efa..6a1.ffabec3...bf5.bf8cf9.19ee8af5.2aefd81..19ee8af5.19ee7cf5.bf5.
....cfe51....ffffffe2..ff8.fffffe.cffffff8.cfffff7..cffffff81dffffff8.ff8.
....3efffb4..fffddffa..ff8.fffce98ffecfff8.efb26b1.8ffecfff88ffecfff8.ff8.
.....16cfff6.ffc..cfe..ff8.ffa...dfd1.6ff8.bfe951..dfd1.6ff8dfd1.6ff8.ff8.
....42..2cfd.ff8..9ff..ff8.ff8...ff9..1ff8.19effe3.ff9..1ff8ff9..1ff8.ff8.
...3fe3..bff.ff8..8ff..ff8.ff8...dfd1.5ff8.75.3ef7.dfd1.5ff8dfd1.6ff8.ff8.
...4fffcdffc.ff8..8ff..ff8.ff8...7ffecfff83ffdcff6.7ffecfff88ffecfff8.ff8.
....9ffffff4.ff8..8ff..ff8.ff8....dffffff82efffff2..dffffff81dffffff8.ff8.
.....6ceea3..bf5..5fb..bf5.bf5....19ee9af5.3aeec4...19ee9af5.19ee8ff8.bf5.
.............................................................35..5ff7.....
............................................................1efdcfff2.....
............................................................1efffff7......
""",
    "crow": """
....................................................................................
....................................................................................
......29dec7...............................cfffffffc................................
.....5efffffa..............................fffffffff................................
....2ffe97af9...............1.......1......4669ff664................................
....afe2...2..ce8ed3.2aeea28f5.4e7.2eb........4ff..3aeeb3..ce5cea1..4de9ce2ce2..ce2.
....ef6.......fffff72effffebfb.bfe.8fd........4ff.3effffe2.ffffffa.3ffffff4ff4..ff4.
....ff4.......ffc791afe88efcff2fff4df8........4ff.bfd77ef7.ffe7bff1bfe8cff4ff4..ff4.
....df6.......ff4...ef6..6feefcfffcff2........4ff.effffff4.ff6.1ff3ef6.2ff4ff4..ff4.
....9fe2...2..ff4...ef6..6fe9fffbfffb.........4ff.ef93331..ff4..ff4ef6.2ff4ef5.1ff4.
....2efe97af8.ff4...afe88efa3fff2eff6.........4ff.aff97b9..ff4..ff4bfe8cff4cfd7cff4.
.....4efffffa.ff4...2effffe2.cfc.9fe1.........4ff.3fffffe..ff4..ff43ffffff44ffffff4.
......29dfd7..ce2....2aeea2..5e6.3e8..........2ec..4befc5..ce2..ce2.4debff4.5de8ce2.
....................................................................997cff1.........
...................................................................3fffff7..........
....................................................................6ced6...........
""",
}


def letters(tone):
    """How much of each point the name covers, 0 to 1, in a strip 16 high and 96 wide."""
    strip = np.zeros((16, 96))
    for y, row in enumerate(NAMES[tone].strip("\n").split("\n")):
        for x, digit in enumerate(row):
            strip[y, x] = 0 if digit == "." else int(digit, 16) / 15
    return strip


def tag(tone):
    """The picture: the name in white with a dark edge, one point wide, on nothing."""
    inner = letters(tone)
    wide = np.pad(inner, 1)
    edge = np.max([wide[1 + b:17 + b, 1 + a:97 + a] for a in (-1, 0, 1) for b in (-1, 0, 1)], axis=0)
    seen = np.maximum(inner, edge)
    part = np.divide(inner, seen, out=np.zeros_like(inner), where=seen > 0)[..., None]
    strip = np.concatenate([np.array(EDGE) * (1 - part) + np.array(WHITE) * part, seen[..., None] * 255], axis=2)
    whole = np.zeros((64, 64, 4))
    whole[32:48], whole[48:64, :32] = strip[:, :64], strip[:, 64:]
    return Picture(np.round(whole).astype(np.uint8), "rgb5a3")


def tag_name(model):
    """What the picture is called: as the disc's, ts103 and the model's number."""
    return f"ts103{model:03d}"
