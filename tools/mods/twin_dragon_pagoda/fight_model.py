#!/usr/bin/env python3
"""How long the pagoda's fights last and what they cost, by a model of them (fight_model.lua says what it plays):

    fight_model.py LEVEL STYLE RUNS [KEY=VALUE...]        for instance: fight_model.py 38 heal2 200 only=Hayate uses=1

It needs the system's Lua 5.4 library (liblua5.4-0). docs/twin-dragon-pagoda.md, slice 3, has the table to hold it
against."""
import ctypes
import ctypes.util
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
MOD = os.path.join(HERE, "..", "..", "..", "assets", "mods", "twin_dragon_pagoda")


def run(path, arguments):
    lua = ctypes.CDLL(ctypes.util.find_library("lua5.4") or "liblua5.4.so.0")
    state, text, whole = ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int
    for name, takes, gives in (("luaL_newstate", [], state), ("luaL_openlibs", [state], None),
                               ("lua_createtable", [state, whole, whole], None),
                               ("lua_pushstring", [state, text], text),
                               ("lua_rawseti", [state, whole, ctypes.c_longlong], None),
                               ("lua_setglobal", [state, text], None), ("luaL_loadfilex", [state, text, text], whole),
                               ("lua_pcallk", [state, whole, whole, whole, ctypes.c_ssize_t, state], whole),
                               ("lua_tolstring", [state, whole, state], text)):
        getattr(lua, name).argtypes, getattr(lua, name).restype = takes, gives
    L = lua.luaL_newstate()
    lua.luaL_openlibs(L)
    lua.lua_createtable(L, 0, 0)
    for i, argument in enumerate(arguments):
        lua.lua_pushstring(L, argument.encode())
        lua.lua_rawseti(L, -2, i + 1)
    lua.lua_setglobal(L, b"arg")
    if lua.luaL_loadfilex(L, path.encode(), None) or lua.lua_pcallk(L, 0, 0, 0, 0, None):
        sys.exit(lua.lua_tolstring(L, -1, None).decode())


if __name__ == "__main__":
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    run(os.path.join(HERE, "fight_model.lua"), [*sys.argv[1:4], "mod=" + MOD, *sys.argv[4:]])
