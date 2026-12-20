// Port (macOS): text conversion, modules, the executable path, the working directory, environment
// variables and console queries of the system interface. Paths are UTF-8 (the macOS file system interface).
#include "host_macos_state.hpp"

#include <cstring>
#include <cstdlib>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <unistd.h>

namespace gt4::host {

static std::string executable_path() {
  std::uint32_t size = 0;
  _NSGetExecutablePath(nullptr, &size);
  std::string path(size, '\0');
  _NSGetExecutablePath(path.data(), &size);
  return path;
}

// The dynamic library of a Windows name: the named library, or the Vulkan loader under its macOS names.
static void *open_library(const char *name) {
  for (const char *candidate : {name, "libvulkan.1.dylib", "libvulkan.dylib", "libMoltenVK.dylib", "@loader/libvulkan.1.dylib"}) {
    if (void *handle = dlopen(candidate, RTLD_NOW | RTLD_LOCAL)) return handle;
    if (std::strstr(candidate, "vulkan") == nullptr && std::strstr(candidate, "SDL3") == nullptr) break;
  }
  return nullptr;
}

} // namespace gt4::host

int WideCharToMultiByte(UINT, DWORD, LPCWSTR source, int, LPSTR target, int target_size, LPCVOID, BOOL *) {
  if (source == nullptr) return 0;
  const std::string text = gt4::host::wide_to_utf8(source);
  const int bytes = static_cast<int>(text.size()) + 1;
  if (target == nullptr) return bytes;
  if (target_size < bytes) return 0;
  std::memcpy(target, text.c_str(), static_cast<std::size_t>(bytes));
  return bytes;
}

int MultiByteToWideChar(UINT, DWORD, LPCSTR source, int, LPWSTR target, int target_size) {
  if (source == nullptr) return 0;
  const std::wstring text = gt4::host::utf8_to_wide(source);
  const int count = static_cast<int>(text.size()) + 1;
  if (target == nullptr) return count;
  if (target_size < count) return 0;
  std::wmemcpy(target, text.c_str(), static_cast<std::size_t>(count));
  return count;
}

HMODULE GetModuleHandleW(LPCWSTR name) { return name == nullptr ? reinterpret_cast<HMODULE>(static_cast<UINT_PTR>(1)) : nullptr; }
HMODULE LoadLibraryExW(LPCWSTR name, HANDLE, DWORD) { return gt4::host::open_library(gt4::host::wide_to_utf8(name).c_str()); }
HMODULE LoadLibraryA(LPCSTR name) { return gt4::host::open_library(name); }
FARPROC GetProcAddress(HMODULE module, const char *name) { return module != nullptr ? dlsym(module, name) : nullptr; }
BOOL FreeLibrary(HMODULE module) { return dlclose(module) == 0 ? TRUE : FALSE; }

DWORD GetModuleFileNameW(HMODULE, LPWSTR path, DWORD size) {
  const std::wstring text = gt4::host::utf8_to_wide(gt4::host::executable_path().c_str());
  if (path == nullptr || size == 0) return static_cast<DWORD>(text.size() + 1);
  std::wcscpy(path, text.c_str());
  return static_cast<DWORD>(text.size());
}

DWORD GetModuleFileNameA(HMODULE, LPSTR path, DWORD size) {
  const std::string text = gt4::host::executable_path();
  if (path == nullptr || size == 0) return static_cast<DWORD>(text.size() + 1);
  std::strcpy(path, text.c_str());
  return static_cast<DWORD>(text.size());
}

BOOL SetCurrentDirectoryW(LPCWSTR path) { return SetCurrentDirectoryA(gt4::host::wide_to_utf8(path).c_str()); }
BOOL SetCurrentDirectoryA(LPCSTR path) { return chdir(path != nullptr ? path : "") == 0 ? TRUE : FALSE; }

// The shortest name of a path is the path itself here.
DWORD GetShortPathNameW(LPCWSTR source, LPWSTR target, DWORD size) {
  if (source == nullptr) return 0;
  const DWORD count = static_cast<DWORD>(std::wcslen(source)) + 1;
  if (target != nullptr && size >= count) std::wcscpy(target, source);
  return count;
}

DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR value, DWORD size) {
  const char *found = name != nullptr ? std::getenv(name) : nullptr;
  if (found == nullptr) return 0;
  const DWORD count = static_cast<DWORD>(std::strlen(found)) + 1;
  if (value != nullptr && size >= count) std::strcpy(value, found);
  return count;
}

DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR value, DWORD size) {
  const std::string found = gt4::host::wide_to_utf8(name);
  std::string text(4096, '\0');
  const DWORD count = GetEnvironmentVariableA(found.c_str(), text.data(), static_cast<DWORD>(text.size()));
  if (count == 0) return 0;
  std::wstring wide = gt4::host::utf8_to_wide(text.c_str());
  const DWORD needed = static_cast<DWORD>(wide.size()) + 1;
  if (value != nullptr && size >= needed) std::wcscpy(value, wide.c_str());
  return needed;
}

int GetACP() { return CP_UTF8; }  // every narrow string of the game is UTF-8 here
HANDLE GetStdHandle(DWORD handle) {
  return reinterpret_cast<HANDLE>(static_cast<INT_PTR>(handle == STD_OUTPUT_HANDLE ? 1 : handle == STD_ERROR_HANDLE ? 2 : 0));
}
BOOL GetConsoleMode(HANDLE, DWORD *) { return FALSE; }  // there is no console of the Windows kind
DWORD GetConsoleProcessList(DWORD *, DWORD) { return 0; }
