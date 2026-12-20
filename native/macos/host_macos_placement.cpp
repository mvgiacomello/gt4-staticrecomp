// Port (macOS): placement of the window (size, position, style, fullscreen) and the displays, in the
// coordinate space of SDL (top-left origin, points), which the game reads only through these functions.
#include "host_macos_state.hpp"

#include <chrono>

namespace gt4::host {

static SDL_DisplayID display_of(HMONITOR monitor) {
  const auto value = reinterpret_cast<UINT_PTR>(monitor);
  return value == 0 ? 0 : static_cast<SDL_DisplayID>(value - 1);
}

static HMONITOR handle_of(SDL_DisplayID display) {
  return display == 0 ? nullptr : reinterpret_cast<HMONITOR>(static_cast<UINT_PTR>(display + 1));
}

static BOOL fill(MONITORINFO *info, SDL_DisplayID display) {
  SDL_Rect bounds{}, work{};
  if (!SDL_GetDisplayBounds(display, &bounds) || !SDL_GetDisplayUsableBounds(display, &work)) return FALSE;
  info->rcMonitor = RECT{bounds.x, bounds.y, bounds.x + bounds.w, bounds.y + bounds.h};
  info->rcWork = RECT{work.x, work.y, work.x + work.w, work.y + work.h};
  info->dwFlags = display == SDL_GetPrimaryDisplay() ? MONITORINFOF_PRIMARY : 0;
  if (info->cbSize >= sizeof(MONITORINFOEXW)) {
    auto *extended = reinterpret_cast<MONITORINFOEXW *>(info);
    std::wcscpy(extended->szDevice, utf8_to_wide(SDL_GetDisplayName(display)).c_str());
  }
  return TRUE;
}

} // namespace gt4::host

HMONITOR MonitorFromWindow(HWND window, DWORD) {
  SDL_Window *sdl = gt4::host::window_sdl(window);
  return gt4::host::handle_of(sdl != nullptr ? SDL_GetDisplayForWindow(sdl) : SDL_GetPrimaryDisplay());
}

BOOL GetMonitorInfoW(HMONITOR monitor, MONITORINFO *info) {
  const SDL_DisplayID display = gt4::host::display_of(monitor);
  return display != 0 ? gt4::host::fill(info, display) : FALSE;
}

// The client area is the whole window here (the title bar of macOS never takes client space).
BOOL AdjustWindowRectEx(RECT *, DWORD, BOOL, DWORD) { return TRUE; }

BOOL GetWindowRect(HWND window, RECT *rect) { return gt4::host::window_rect(window, rect); }

BOOL GetClientRect(HWND window, RECT *rect) {
  SDL_Window *sdl = gt4::host::window_sdl(window);
  if (sdl == nullptr) return FALSE;
  int width = 0, height = 0;
  SDL_GetWindowSize(sdl, &width, &height);
  *rect = RECT{0, 0, width, height};
  return TRUE;
}

static gt4::host::Window *find(HWND handle) {
  for (gt4::host::Window &window : gt4::host::windows)
    if (window.handle == handle) return &window;
  return nullptr;
}

LONG GetWindowLongW(HWND window, int index) {
  const gt4::host::Window *found = find(window);
  return index == GWL_STYLE && found != nullptr ? static_cast<LONG>(found->style) : 0;
}

LONG SetWindowLongW(HWND window, int index, LONG value) {
  gt4::host::Window *found = find(window);
  if (index != GWL_STYLE || found == nullptr) return 0;
  const LONG previous = static_cast<LONG>(found->style);
  found->style = static_cast<DWORD>(value);
  return previous;
}

// A popup window of the size of its display is borderless fullscreen (SDL keeps the menu bar and Dock away
// on request; the game's fullscreen is borderless, as on Windows). Otherwise the window is placed and sized.
BOOL SetWindowPos(HWND window, HWND, int x, int y, int width, int height, UINT flags) {
  SDL_Window *sdl = gt4::host::window_sdl(window);
  if (sdl == nullptr) return FALSE;
  const DWORD style = static_cast<DWORD>(GetWindowLongW(window, GWL_STYLE));
  SDL_Rect bounds{};
  const SDL_DisplayID display = SDL_GetDisplayForWindow(sdl);
  const bool covers_display = display != 0 && SDL_GetDisplayBounds(display, &bounds) && (style & WS_POPUP) &&
      width == bounds.w && height == bounds.h;
  if (covers_display && !(SDL_GetWindowFlags(sdl) & SDL_WINDOW_FULLSCREEN)) return SDL_SetWindowFullscreen(sdl, true) ? TRUE : FALSE;
  if (SDL_GetWindowFlags(sdl) & SDL_WINDOW_FULLSCREEN) SDL_SetWindowFullscreen(sdl, false);
  if (!(flags & SWP_NOMOVE)) SDL_SetWindowPosition(sdl, x, y);
  if (!(flags & SWP_NOSIZE)) SDL_SetWindowSize(sdl, width, height);
  return TRUE;
}

UINT_PTR SetTimer(HWND, UINT_PTR id, UINT, void *) { return id; }
BOOL KillTimer(HWND, UINT_PTR) { return TRUE; }

ULONGLONG GetTickCount64() {
  return static_cast<ULONGLONG>(std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count());
}

void Sleep(DWORD milliseconds) {
  if (milliseconds != 0) SDL_Delay(milliseconds);
}

// The performance counter counts nanoseconds of the same monotonic clock as GetTickCount64.
BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency) {
  frequency->QuadPart = 1000000000ll;
  return TRUE;
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *counter) {
  counter->QuadPart = static_cast<LONGLONG>(std::chrono::duration_cast<std::chrono::nanoseconds>(
      std::chrono::steady_clock::now().time_since_epoch()).count());
  return TRUE;
}

// A waitable timer is an event with a wake-up time; the wait (host_macos_files.cpp) sleeps until it.
HANDLE CreateWaitableTimerExW(LPVOID, LPCWSTR, DWORD, DWORD) {
  auto *timer = new gt4::host::Event();
  timer->timer = true;
  return timer;
}

BOOL SetWaitableTimer(HANDLE timer, const LARGE_INTEGER *due_time, LONG, void *, LPVOID, BOOL) {
  if (due_time->QuadPart >= 0) return FALSE;  // only relative times are used
  const auto delay = std::chrono::nanoseconds(-due_time->QuadPart * 100);
  static_cast<gt4::host::Event *>(timer)->deadline = std::chrono::steady_clock::now() + delay;
  return TRUE;
}

BOOL CancelWaitableTimer(HANDLE timer) {
  static_cast<gt4::host::Event *>(timer)->deadline = std::chrono::steady_clock::time_point::max();
  return TRUE;
}
