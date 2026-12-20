// Port (macOS): state shared by the host_macos*.cpp files (the implementation of native/macos/windows.h).
#pragma once

#include "windows.h"

#include <condition_variable>
#include <deque>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace gt4::host {

// The window procedure of the class the game registered (the game has one window class).
inline WNDPROC procedure = nullptr;

struct Window {
  HWND handle = nullptr;
  SDL_Window *sdl = nullptr;
  DWORD style = 0;
};
inline std::vector<Window> windows;

// Messages already produced from SDL events and not yet read by the game's message loop.
inline std::deque<MSG> messages;

// File handles of CreateFileW/CreateFileA (small integers); every other handle is not a file.
inline std::set<int> file_descriptors;

// The error code of the last file lock that failed (GetLastError reports it).
inline thread_local DWORD lock_error = 0;

// An event of CreateEventW, or a waitable timer (one wake-up time).
struct Event {
  bool manual_reset = false;
  bool signaled = false;
  bool timer = false;
  std::chrono::steady_clock::time_point deadline{};
  std::mutex mutex;
  std::condition_variable changed;
};

std::string wide_to_utf8(const WCHAR *text, int length = -1);
std::wstring utf8_to_wide(const char *text, int length = -1);
SDL_Window *window_sdl(HWND handle);
BOOL window_rect(HWND handle, RECT *rect);

// Adds a message to the end of the game's message queue.
inline void post(UINT message, WPARAM first, LPARAM second, HWND handle = nullptr) {
  messages.push_back(MSG{handle, message, first, second, 0, POINT{}});
}

} // namespace gt4::host
