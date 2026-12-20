// Port (macOS): window, display and thread queries of the system interface (window.cpp reads them for the
// monitor choice and for diagnostics that only have a Windows meaning).
#include "host_macos_state.hpp"

#include <algorithm>

BOOL IsWindow(HWND window) { return gt4::host::window_sdl(window) != nullptr ? TRUE : FALSE; }
BOOL IsWindowVisible(HWND window) {
  SDL_Window *sdl = gt4::host::window_sdl(window);
  return sdl != nullptr && (SDL_GetWindowFlags(sdl) & SDL_WINDOW_HIDDEN) == 0 ? TRUE : FALSE;
}
BOOL IsIconic(HWND window) {
  SDL_Window *sdl = gt4::host::window_sdl(window);
  return sdl != nullptr && (SDL_GetWindowFlags(sdl) & SDL_WINDOW_MINIMIZED) != 0 ? TRUE : FALSE;
}
BOOL IsHungAppWindow(HWND) { return FALSE; }
HWND FindWindowW(LPCWSTR, LPCWSTR) { return nullptr; }

BOOL EnumWindows(WNDENUMPROC procedure, LPARAM parameter) {
  for (const gt4::host::Window &window : gt4::host::windows)
    if (!procedure(window.handle, parameter)) return FALSE;
  return TRUE;
}

BOOL PtInRect(const RECT *rect, POINT point) {
  return point.x >= rect->left && point.x < rect->right && point.y >= rect->top && point.y < rect->bottom ? TRUE : FALSE;
}

BOOL ScreenToClient(HWND window, POINT *point) {
  RECT rect{};
  if (!gt4::host::window_rect(window, &rect)) return FALSE;
  point->x -= rect.left;
  point->y -= rect.top;
  return TRUE;
}

static SDL_DisplayID display_at(POINT point) {
  int count = 0;
  const SDL_DisplayID *displays = SDL_GetDisplays(&count);
  for (int index = 0; displays != nullptr && index < count; ++index) {
    SDL_Rect bounds{};
    if (SDL_GetDisplayBounds(displays[index], &bounds) && point.x >= bounds.x && point.x < bounds.x + bounds.w &&
        point.y >= bounds.y && point.y < bounds.y + bounds.h)
      return displays[index];
  }
  return 0;
}

HMONITOR MonitorFromPoint(POINT point, DWORD) {
  const SDL_DisplayID display = display_at(point);
  return display != 0 ? reinterpret_cast<HMONITOR>(static_cast<UINT_PTR>(display + 1)) : nullptr;
}

static BOOL fill_monitor(MONITORINFO *info, SDL_DisplayID display) {
  SDL_Rect bounds{}, work{};
  if (!SDL_GetDisplayBounds(display, &bounds) || !SDL_GetDisplayUsableBounds(display, &work)) return FALSE;
  info->rcMonitor = RECT{bounds.x, bounds.y, bounds.x + bounds.w, bounds.y + bounds.h};
  info->rcWork = RECT{work.x, work.y, work.x + work.w, work.y + work.h};
  info->dwFlags = display == SDL_GetPrimaryDisplay() ? MONITORINFOF_PRIMARY : 0;
  if (info->cbSize >= sizeof(MONITORINFOEXW)) {
    auto *extended = reinterpret_cast<MONITORINFOEXW *>(info);
    std::wcscpy(extended->szDevice, gt4::host::utf8_to_wide(SDL_GetDisplayName(display)).c_str());
  }
  return TRUE;
}

BOOL EnumDisplayMonitors(HDC, const RECT *, MONITORENUMPROC procedure, LPARAM parameter) {
  int count = 0;
  const SDL_DisplayID *displays = SDL_GetDisplays(&count);
  for (int index = 0; displays != nullptr && index < count; ++index) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof info;
    if (!fill_monitor(reinterpret_cast<MONITORINFO *>(&info), displays[index])) continue;
    if (!procedure(reinterpret_cast<HMONITOR>(static_cast<UINT_PTR>(displays[index] + 1)), nullptr, &info.rcMonitor, parameter)) return FALSE;
  }
  return TRUE;
}

UINT SetErrorMode(UINT) { return 0; }
BOOL GetModuleHandleExW(DWORD, LPCWSTR, HMODULE *module) { *module = reinterpret_cast<HMODULE>(static_cast<UINT_PTR>(1)); return TRUE; }
DWORD SuspendThread(HANDLE) { return static_cast<DWORD>(-1); }
DWORD ResumeThread(HANDLE) { return static_cast<DWORD>(-1); }
BOOL DuplicateHandle(HANDLE, HANDLE, HANDLE, HANDLE *target, DWORD, BOOL, DWORD) { *target = nullptr; return TRUE; }
