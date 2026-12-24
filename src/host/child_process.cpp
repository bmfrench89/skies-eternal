/* Running a program and reading its output (child_process.h). */

#include "child_process.h"

#include <cerrno>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <windows.h>
#else
#include <csignal>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#endif

namespace skies {

#ifdef _WIN32
static std::wstring widen(const std::string &text) {
  int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
  std::wstring wide(n > 0 ? n - 1 : 0, L'\0');
  if (n > 1) {
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), n);
  }
  return wide;
}

/* One argument quoted the way CommandLineToArgvW reads it back. */
static std::wstring quoted(const std::wstring &arg) {
  std::wstring out = L"\"";
  size_t slashes = 0;
  for (wchar_t c : arg) {
    if (c == L'\\') {
      slashes++;
      continue;
    }
    out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
    slashes = 0;
    out += c;
  }
  out.append(slashes * 2, L'\\');
  return out + L"\"";
}

bool Child::start(const std::string &program, const std::vector<std::string> &args, std::string *error) {
  SECURITY_ATTRIBUTES inherit{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
  HANDLE read_end = nullptr, write_end = nullptr;
  if (!CreatePipe(&read_end, &write_end, &inherit, 0)) {
    *error = "could not make a pipe";
    return false;
  }
  SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);
  std::wstring line = quoted(widen(program));
  for (const std::string &arg : args) {
    line += L" " + quoted(widen(arg));
  }
  STARTUPINFOW startup{};
  startup.cb = sizeof startup;
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  startup.hStdOutput = write_end;
  startup.hStdError = write_end;
  PROCESS_INFORMATION info{};
  BOOL made = CreateProcessW(widen(program).c_str(), line.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &startup, &info);
  CloseHandle(write_end);
  if (!made) {
    CloseHandle(read_end);
    *error = "could not start " + program;
    return false;
  }
  CloseHandle(info.hThread);
  process_ = info.hProcess;
  output_ = read_end;
  return true;
}

bool Child::read(std::string *chunk) {
  char buffer[4096];
  DWORD got = 0;
  if (!ReadFile(output_, buffer, sizeof buffer, &got, nullptr) || got == 0) {
    return false;
  }
  chunk->assign(buffer, got);
  return true;
}

int Child::wait() {
  DWORD code = (DWORD)-1;
  WaitForSingleObject(process_, INFINITE);
  GetExitCodeProcess(process_, &code);
  CloseHandle(process_);
  CloseHandle(output_);
  process_ = output_ = nullptr;
  return (int)code;
}

void Child::kill() {
  if (process_ != nullptr) {
    TerminateProcess(process_, 1);
  }
}

extern "C" void skies_replace_process(char *const args[]) {
  /* The path itself, not args[0], which may be a bare name found on the PATH. */
  std::wstring program(32768, L'\0');
  const DWORD length = GetModuleFileNameW(nullptr, program.data(), (DWORD)program.size());
  if (length == 0 || length >= program.size() || args[0] == nullptr) {
    return;
  }
  program.resize(length);
  std::wstring line = quoted(program);
  for (size_t i = 1; args[i] != nullptr; ++i) {
    line += L" " + quoted(widen(args[i]));
  }
  STARTUPINFOW startup{};
  startup.cb = sizeof startup;
  PROCESS_INFORMATION info{};
  if (CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &info)) {
    _exit(0); /* as _execv leaves: the caller has shut everything down */
  }
}
#else
bool Child::start(const std::string &program, const std::vector<std::string> &args, std::string *error) {
  int pipe_ends[2];
  if (pipe(pipe_ends) != 0) {
    *error = "could not make a pipe";
    return false;
  }
  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_adddup2(&actions, pipe_ends[1], STDOUT_FILENO);
  posix_spawn_file_actions_adddup2(&actions, pipe_ends[1], STDERR_FILENO);
  posix_spawn_file_actions_addclose(&actions, pipe_ends[0]);
  posix_spawn_file_actions_addclose(&actions, pipe_ends[1]);
  std::vector<char *> argv;
  argv.push_back(const_cast<char *>(program.c_str()));
  for (const std::string &arg : args) {
    argv.push_back(const_cast<char *>(arg.c_str()));
  }
  argv.push_back(nullptr);
  int status = posix_spawn(&pid_, program.c_str(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  close(pipe_ends[1]);
  if (status != 0) {
    close(pipe_ends[0]);
    pid_ = -1;
    *error = "could not start " + program + ": " + std::strerror(status);
    return false;
  }
  output_ = pipe_ends[0];
  return true;
}

bool Child::read(std::string *chunk) {
  char buffer[4096];
  for (;;) {
    ssize_t got = ::read(output_, buffer, sizeof buffer);
    if (got > 0) {
      chunk->assign(buffer, (size_t)got);
      return true;
    }
    if (got < 0 && errno == EINTR) {
      continue;
    }
    return false;
  }
}

int Child::wait() {
  int status = 0;
  while (waitpid(pid_, &status, 0) < 0 && errno == EINTR) {
  }
  close(output_);
  output_ = -1;
  pid_ = -1;
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

void Child::kill() {
  if (pid_ > 0) {
    ::kill(pid_, SIGTERM);
  }
}
#endif

} // namespace skies
