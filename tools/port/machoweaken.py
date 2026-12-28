#!/usr/bin/env python3
"""Make one symbol of a 64-bit Mach-O object a weak definition, in place.

cmake/SkiesRust.cmake runs it on the game's prelinked Rust for macOS. Apple's linker takes
at most three exception personality routines in one program. The game has C++'s,
Objective-C's (when SDL is linked statically, as in the app) and Rust's, but Rust's twice:
nod is a Rust library too. As a weak definition ours gives way to nod's copy of the same
function, so three are left. A Python script because neither Xcode nor Homebrew's Rust has
an objcopy.

    machoweaken.py OBJECT SYMBOL
"""

import struct
import sys

MH_MAGIC_64 = 0xFEEDFACF
LC_SYMTAB = 2
N_STAB = 0xE0
N_PEXT = 0x10
N_TYPE = 0x0E
N_SECT = 0x0E
N_EXT = 0x01
N_WEAK_DEF = 0x0080


def weaken(data, name):
    """Set N_WEAK_DEF on `name` in the bytearray `data`; ValueError when it isn't there
    as an external definition."""
    if len(data) < 32 or struct.unpack_from("<I", data, 0)[0] != MH_MAGIC_64:
        raise ValueError("not a 64-bit little-endian Mach-O file")
    wanted = name.encode()
    commands = struct.unpack_from("<I", data, 16)[0]
    offset = 32
    for _ in range(commands):
        command, size = struct.unpack_from("<II", data, offset)
        if command == LC_SYMTAB:
            symbols, count, strings, strings_size = struct.unpack_from("<IIII", data, offset + 8)
            for entry in range(symbols, symbols + 16 * count, 16):
                string, kind = struct.unpack_from("<IB", data, entry)
                start = strings + string
                if data[start:data.index(b"\0", start, strings + strings_size)] != wanted:
                    continue
                if kind & N_STAB or kind & N_TYPE != N_SECT:
                    continue
                if not kind & N_EXT or kind & N_PEXT:
                    raise ValueError(f"{name} is private to the object")
                flags = struct.unpack_from("<H", data, entry + 6)[0]
                struct.pack_into("<H", data, entry + 6, flags | N_WEAK_DEF)
                return
        offset += size
    raise ValueError(f"{name} is not defined in the object")


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    path, name = sys.argv[1:]
    with open(path, "r+b") as file:
        data = bytearray(file.read())
        try:
            weaken(data, name)
        except ValueError as error:
            sys.exit(f"{path}: {error}")
        file.seek(0)
        file.write(data)


if __name__ == "__main__":
    main()
