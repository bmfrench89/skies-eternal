#pragma once

#ifdef _WIN32
/* Starts this executable again in the process's place, with `args` (UTF-8, args[0] the
 * program, NULL at the end); it returns only when that failed. The runtime's own _execv joins
 * the arguments with no quotes and reads them in the ANSI code page, so a folder or a disc
 * with a space in its name reached the new process in pieces, and an accented one garbled. */
#ifdef __cplusplus
extern "C"
#endif
void skies_replace_process(char *const args[]);
#endif
