// Port (macOS): the few Microsoft C run-time functions that otherwise portable sources call by their
// MSVC names. CMake includes this file ahead of every source file of the macOS build only
// (root CMakeLists.txt); the Windows build never sees it. Each function keeps the MSVC contract.
#pragma once

// Plain C sources (the achievements library has some) need nothing from this file.
#ifdef __cplusplus

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <initializer_list>
#include <mach/mach_time.h>

// Sets an environment variable; an empty value removes it. Returns 0 on success, otherwise EINVAL.
inline int _putenv_s(const char *name, const char *value) noexcept {
    if (name == nullptr || *name == '\0' || std::strchr(name, '=') != nullptr) return EINVAL;
    if (value != nullptr && *value != '\0') return setenv(name, value, 1) == 0 ? 0 : EINVAL;
    return unsetenv(name) == 0 ? 0 : EINVAL;
}

// Opens a file. Returns 0 on success; on failure *stream is NULL and the return value is the error code.
inline int fopen_s(std::FILE **stream, const char *file, const char *mode) noexcept {
    if (stream == nullptr) return EINVAL;
    *stream = nullptr;
    std::FILE *opened = std::fopen(file, mode);
    if (opened == nullptr) return errno;
    *stream = opened;
    return 0;
}

// Opens a temporary file that is removed when it is closed. Same contract as fopen_s.
inline int tmpfile_s(std::FILE **stream) noexcept {
    if (stream == nullptr) return EINVAL;
    *stream = nullptr;
    std::FILE *opened = std::tmpfile();
    if (opened == nullptr) return errno;
    *stream = opened;
    return 0;
}

// The x86 timestamp counter is read directly only by the performance scopes (perf_clock.hpp). On macOS that
// path is never enabled (perf_clock.cpp keeps the steady clock), so a monotonic counter stands in for the call.
#  include <cerrno>
#  include <string>
#  include <unistd.h>
inline int _dupenv_s(char **value, std::size_t *length, const char *name) noexcept {
    const char *found = std::getenv(name != nullptr ? name : "");
    if (found == nullptr) return errno != 0 ? errno : 22; // EINVAL: not found
    *value = strdup(found);
    *length = std::strlen(found);
    return 0;
}
inline std::uint64_t gt4_port_rdtsc() noexcept { return mach_absolute_time(); }
inline int _dup2(int from, int to) noexcept { return dup2(from, to) < 0 ? -1 : 0; }
inline int _wfreopen_s(std::FILE **stream, const char *path, const wchar_t *mode, std::FILE *target) noexcept {
    std::string flags;
    for (const wchar_t *m = mode; m != nullptr && *m; ++m) flags += static_cast<char>(*m);
    *stream = std::freopen(path, flags.c_str(), target);
    return *stream != nullptr ? 0 : 1;
}
inline int _wfreopen_s(std::FILE **stream, const wchar_t *path, const wchar_t *mode, std::FILE *target) noexcept {
    std::string narrow;
    for (const wchar_t *p = path; p != nullptr && *p; ++p) narrow += static_cast<char>(*p);  // ASCII paths only
    std::string flags;
    for (const wchar_t *m = mode; m != nullptr && *m; ++m) flags += static_cast<char>(*m);
    *stream = std::freopen(narrow.c_str(), flags.c_str(), target);
    return *stream != nullptr ? 0 : 1;
}
#define __builtin_ia32_rdtsc() gt4_port_rdtsc()

#endif // __cplusplus
