/*
 * A program the port runs beside itself and reads the output of: dcaudio, for the Dreamcast
 * imports (src/features/launcher/dc_import.cpp, src/features/restorations).
 *
 * It is started with posix_spawn on macOS, Linux and Android (SDL's process API has no
 * Android backend) and CreateProcessW on Windows, its output and errors on one pipe.
 */
#pragma once

#ifdef __cplusplus
#include <string>
#include <vector>

#ifndef _WIN32
#include <sys/types.h>
#endif

namespace skies {

/* A child process whose standard output and errors come back on one pipe. */
class Child {
public:
  bool start(const std::string &program, const std::vector<std::string> &args, std::string *error);
  /* The next chunk of output; false at its end. */
  bool read(std::string *chunk);
  int wait(); /* the exit status, or -1 when it was killed or failed */
  void kill();

private:
#ifdef _WIN32
  void *process_ = nullptr; /* HANDLEs */
  void *output_ = nullptr;
#else
  pid_t pid_ = -1;
  int output_ = -1;
#endif
};

} // namespace skies
#endif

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
