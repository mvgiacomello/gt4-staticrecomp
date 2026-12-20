// Port (macOS): the message loop. SDL events become the window messages the game's window procedure acts on
// (close, destruction, size, move, focus, the cursor over the client area, key presses); every other event
// is dropped, as a window procedure that passes them on would.
#include "host_macos_state.hpp"
#include "host_macos_menu.hpp"

#include <cstring>

namespace gt4::host {

static UINT virtual_key_of(SDL_Keycode key) {
  if (key >= 'a' && key <= 'z') return static_cast<UINT>(key - 'a' + 'A');
  if (key >= 'A' && key <= 'Z') return static_cast<UINT>(key);
  if (key >= '0' && key <= '9') return static_cast<UINT>(key);
  switch (key) {
    case SDLK_BACKSPACE: return VK_BACK;
    case SDLK_TAB: return VK_TAB;
    case SDLK_RETURN: case SDLK_KP_ENTER: return VK_RETURN;
    case SDLK_ESCAPE: return VK_ESCAPE;
    case SDLK_SPACE: return VK_SPACE;
    case SDLK_PAGEUP: return VK_PRIOR;
    case SDLK_PAGEDOWN: return VK_NEXT;
    case SDLK_END: return VK_END;
    case SDLK_HOME: return VK_HOME;
    case SDLK_LEFT: return VK_LEFT;
    case SDLK_UP: return VK_UP;
    case SDLK_RIGHT: return VK_RIGHT;
    case SDLK_DOWN: return VK_DOWN;
    case SDLK_PRINTSCREEN: return VK_SNAPSHOT;
    case SDLK_INSERT: return VK_INSERT;
    case SDLK_DELETE: return VK_DELETE;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return VK_SHIFT;
    case SDLK_LCTRL: case SDLK_RCTRL: return VK_CONTROL;
    case SDLK_LALT: case SDLK_RALT: return VK_MENU;
    case SDLK_LGUI: return VK_LWIN;
    case SDLK_RGUI: return VK_RWIN;
    case SDLK_CAPSLOCK: return VK_CAPITAL;
    case SDLK_NUMLOCKCLEAR: return VK_NUMLOCK;
    case SDLK_SCROLLLOCK: return VK_SCROLL;
    case SDLK_PAUSE: return VK_PAUSE;
    case SDLK_APPLICATION: return VK_APPS;
    default: break;
  }
  if (key >= SDLK_F1 && key <= SDLK_F12) return static_cast<UINT>(key - SDLK_F1 + VK_F1);
  if (key >= SDLK_KP_1 && key <= SDLK_KP_9) return static_cast<UINT>(key - SDLK_KP_1 + VK_NUMPAD1);
  return key == SDLK_KP_0 ? VK_NUMPAD0 : 0;
}

// One SDL event into one message; true when the event became a message.
static bool translate(const SDL_Event &event, MSG &message) {
  message = MSG{};
  switch (event.type) {
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      message.message = WM_CLOSE;
      return true;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      message.message = WM_SIZE;
      message.lParam = MAKELONG(event.window.data1, event.window.data2);
      return true;
    case SDL_EVENT_WINDOW_MOVED:
      message.message = WM_MOVE;
      return true;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
      post(WM_SETFOCUS, 0, 0, message.hwnd);
      message.message = WM_ACTIVATE;
      message.lParam = 1;  // WA_ACTIVE
      return true;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
      message.message = WM_KILLFOCUS;
      return true;
    case SDL_EVENT_MOUSE_MOTION:
      message.message = WM_SETCURSOR;
      message.wParam = reinterpret_cast<WPARAM>(message.hwnd);
      message.lParam = MAKELONG(HTCLIENT, 0x0200);  // over the client area, mouse move
      return true;
    case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: {
      const UINT key = virtual_key_of(event.key.key);
      if (key == 0) return false;
      const bool system = (event.key.mod & SDL_KMOD_ALT) != 0 || key == VK_MENU || key == VK_LWIN || key == VK_RWIN;
      message.message = event.type == SDL_EVENT_KEY_DOWN ? (system ? WM_SYSKEYDOWN : WM_KEYDOWN)
                                                         : (system ? WM_SYSKEYUP : WM_KEYUP);
      message.wParam = key;
      message.lParam = event.key.repeat ? (1ll << 30) : 0;
      return true;
    }
    default:
      return false;
  }
}

} // namespace gt4::host

BOOL PeekMessageW(MSG *message, HWND, UINT, UINT, UINT) {
  if (!gt4::host::messages.empty()) {
    *message = gt4::host::messages.front();
    gt4::host::messages.pop_front();
    return TRUE;
  }
  SDL_Event event{};
  while (SDL_PollEvent(&event)) {
    // The settings window (Cmd+,) sees every event first; while it has the keyboard the game reads none.
    if (gt4::host::menu_handle_event(event)) continue;
    MSG translated{};
    const bool window_event = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
    translated.hwnd = window_event ? reinterpret_cast<HWND>(SDL_GetWindowFromID(event.window.windowID)) : nullptr;
    if (gt4::host::translate(event, translated)) {
      *message = translated;
      gt4::host::menu_frame();
      return TRUE;
    }
  }
  gt4::host::menu_frame();
  return FALSE;
}

BOOL TranslateMessage(const MSG *) { return TRUE; }

LRESULT DispatchMessageW(const MSG *message) {
  if (message->hwnd == nullptr || gt4::host::procedure == nullptr) return 0;
  return gt4::host::procedure(message->hwnd, message->message, message->wParam, message->lParam);
}

void PostQuitMessage(int code) { gt4::host::post(WM_QUIT, static_cast<WPARAM>(code), 0); }

BOOL PostMessageW(HWND window, UINT message, WPARAM first, LPARAM second) {
  gt4::host::post(message, first, second, window);
  return TRUE;
}
