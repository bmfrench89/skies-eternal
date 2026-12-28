/*
 * Save states: the file-scope variables between this and kept_end.h
 * belong to the running game, and a state saves them with the game's own (save_state.c, "game
 * data"). No include guard: a source may have several stretches.
 *
 * For what a feature carries from frame to frame. A setting, a cache that checks what it was made
 * from, a host pointer or handle and a count for the log stay outside; so do constants, which do
 * not compile inside. A static within a function is outside wherever it stands.
 */
#if defined(__APPLE__)
#pragma clang attribute push(__attribute__((section("__DATA,__skies_data"))), apply_to = variable(is_global))
#elif defined(_WIN32)
#pragma section(".skdat$m", read, write)
#pragma clang attribute push(__attribute__((section(".skdat$m"))), apply_to = variable(is_global))
#else
#pragma clang attribute push(__attribute__((section("skies_data"))), apply_to = variable(is_global))
#endif
