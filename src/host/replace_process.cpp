/* Starting the game again on Windows (replace_process.h). */

#include "replace_process.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <process.h>
#include <windows.h>

#include <string>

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
#endif
