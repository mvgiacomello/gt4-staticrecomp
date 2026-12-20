// Port (macOS): windows, displays, cursor, timers and clock of the system interface (host_macos_events.cpp has
// the message loop). One SDL window stands for each window the game creates.
#include "host_macos_state.hpp"

#include <chrono>
#include <cstdlib>

namespace gt4::host {

std::string wide_to_utf8(const WCHAR *text, int length) {
  std::string result;
  for (int i = 0; text != nullptr && (length < 0 ? text[i] != 0 : i < length); ++i) {
    std::uint32_t point = static_cast<std::uint32_t>(text[i]);
    if (point < 0x80) result += static_cast<char>(point);
    else if (point < 0x800) { result += static_cast<char>(0xC0 | (point >> 6)); result += static_cast<char>(0x80 | (point & 0x3F)); }
    else if (point < 0x10000) { result += static_cast<char>(0xE0 | (point >> 12)); result += static_cast<char>(0x80 | ((point >> 6) & 0x3F));
                               result += static_cast<char>(0x80 | (point & 0x3F)); }
    else { result += static_cast<char>(0xF0 | (point >> 18)); result += static_cast<char>(0x80 | ((point >> 12) & 0x3F));
           result += static_cast<char>(0x80 | ((point >> 6) & 0x3F)); result += static_cast<char>(0x80 | (point & 0x3F)); }
  }
  return result;
}

std::wstring utf8_to_wide(const char *text, int length) {
  std::wstring result;
  std::size_t size = length < 0 ? std::strlen(text) : static_cast<std::size_t>(length);
  for (std::size_t i = 0; text != nullptr && i < size;) {
    unsigned char lead = static_cast<unsigned char>(text[i++]);
    std::uint32_t point = lead;
    int extra = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
    if (extra) point = lead & (0x1F >> extra);
    for (int n = 0; n < extra && i < size; ++n) point = (point << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
    result += static_cast<wchar_t>(point);
  }
  return result;
}

SDL_Window *window_sdl(HWND handle) {
  for (const Window &window : windows)
    if (window.handle == handle) return window.sdl;
  return nullptr;
}

BOOL window_rect(HWND handle, RECT *rect) {
  SDL_Window *sdl = window_sdl(handle);
  if (sdl == nullptr) return FALSE;
  int x = 0, y = 0, width = 0, height = 0;
  SDL_GetWindowPosition(sdl, &x, &y);
  SDL_GetWindowSize(sdl, &width, &height);
  *rect = RECT{x, y, x + width, y + height};
  return TRUE;
}

static HMONITOR monitor_of(SDL_DisplayID display) {
  return display == 0 ? nullptr : reinterpret_cast<HMONITOR>(static_cast<UINT_PTR>(display + 1));
}

static SDL_DisplayID display_of(HMONITOR monitor) {
  const auto value = reinterpret_cast<UINT_PTR>(monitor);
  return value == 0 ? 0 : static_cast<SDL_DisplayID>(value - 1);
}

} // namespace gt4::host

ATOM RegisterClassW(const WNDCLASSW *window_class) {
  SDL_SetMainReady();
  if (!SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_EVENTS)) return 0;
  gt4::host::procedure = window_class->lpfnWndProc;
  return 1;
}

HWND CreateWindowExW(DWORD, LPCWSTR, LPCWSTR title, DWORD style, int x, int y, int width, int height,
                     HWND, HMENU, HINSTANCE, LPVOID) {
  // Port (macOS): the surface follows the display's pixels (a Retina display has two per point), so the
  // game image is composed at the display's resolution instead of being magnified by the system.
  SDL_WindowFlags flags = SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
  flags |= (style & WS_POPUP) ? SDL_WINDOW_BORDERLESS : SDL_WINDOW_RESIZABLE;
  SDL_Window *sdl = SDL_CreateWindow(gt4::host::wide_to_utf8(title).c_str(), width, height, flags);
  if (sdl == nullptr) return nullptr;
  SDL_SetWindowPosition(sdl, x == CW_USEDEFAULT ? SDL_WINDOWPOS_CENTERED : x, y == CW_USEDEFAULT ? SDL_WINDOWPOS_CENTERED : y);
  if (style & WS_VISIBLE) SDL_ShowWindow(sdl);
  gt4::host::Window window;
  window.handle = reinterpret_cast<HWND>(sdl);
  window.sdl = sdl;
  window.style = style;
  gt4::host::windows.push_back(window);
  return window.handle;
}

BOOL DestroyWindow(HWND window) {
  SDL_Window *sdl = gt4::host::window_sdl(window);
  if (sdl == nullptr) return FALSE;
  SDL_DestroyWindow(sdl);
  for (auto it = gt4::host::windows.begin(); it != gt4::host::windows.end(); ++it)
    if (it->handle == window) { gt4::host::windows.erase(it); break; }
  gt4::host::post(WM_DESTROY, 0, 0, window);
  return TRUE;
}

LRESULT DefWindowProcW(HWND, UINT, WPARAM, LPARAM) { return 0; }
BOOL SetProcessDPIAware() { return TRUE; }
HGDIOBJ GetStockObject(int) { return reinterpret_cast<HGDIOBJ>(static_cast<UINT_PTR>(1)); }
HCURSOR LoadCursorW(HINSTANCE, LPCWSTR) { return reinterpret_cast<HCURSOR>(static_cast<UINT_PTR>(1)); }
HICON LoadIconW(HINSTANCE, LPCWSTR) { return reinterpret_cast<HICON>(static_cast<UINT_PTR>(1)); }
HCURSOR SetCursor(HCURSOR cursor) {
  cursor == nullptr ? SDL_HideCursor() : SDL_ShowCursor();
  return cursor;
}

BOOL GetCursorPos(POINT *point) {
  float x = 0.0f, y = 0.0f;
  if (!SDL_GetGlobalMouseState(&x, &y)) return FALSE;
  point->x = static_cast<LONG>(x);
  point->y = static_cast<LONG>(y);
  return TRUE;
}

HWND WindowFromPoint(POINT point) {
  RECT rect{};
  for (const gt4::host::Window &window : gt4::host::windows) {
    if (!gt4::host::window_rect(window.handle, &rect)) continue;
    if (point.x >= rect.left && point.x < rect.right && point.y >= rect.top && point.y < rect.bottom) return window.handle;
  }
  return nullptr;
}

HWND GetWindow(HWND, UINT) { return nullptr; }
HWND SetFocus(HWND window) { return SDL_RaiseWindow(gt4::host::window_sdl(window)) ? window : nullptr; }
HWND GetForegroundWindow() { return reinterpret_cast<HWND>(SDL_GetKeyboardFocus()); }
int GetClassNameW(HWND, LPWSTR name, int size) {
  const std::wstring name_text = L"GT4NativeVulkanPilot";
  if (size < static_cast<int>(name_text.size()) + 1) return 0;
  std::wcscpy(name, name_text.c_str());
  return static_cast<int>(name_text.size());
}

// A message box of SDL (a native panel); the console does not exist here.
int MessageBoxW(HWND, LPCWSTR text, LPCWSTR caption, UINT type) {
  return MessageBoxA(nullptr, gt4::host::wide_to_utf8(text).c_str(), gt4::host::wide_to_utf8(caption).c_str(), type);
}

int MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT) {
  std::fprintf(stderr, "%s: %s\n", caption != nullptr ? caption : "", text != nullptr ? text : "");
  std::fflush(stderr);
  if (getenv("GT4_NO_MESSAGE_BOX") == nullptr)  // a plain message on a terminal has no dialog to click
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, caption, text, nullptr);
  return 1;
}

BOOL FreeConsole() { return TRUE; }
