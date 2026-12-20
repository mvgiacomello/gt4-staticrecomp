// Port (macOS): keyboard state of the system interface: the virtual key values the game's bindings store,
// read from SDL's keyboard state at the last message poll (host_macos_messages.cpp).
#include "host_macos_state.hpp"
#include "host_macos_menu.hpp"

#include <cstring>

namespace gt4::host {

// The SDL key of a virtual key (the left one of a pair); unknown keys give SDLK_UNKNOWN.
static SDL_Keycode key_of(int key) {
  if (key >= 'A' && key <= 'Z') return key;
  if (key >= '0' && key <= '9') return key;
  if (key >= VK_F1 && key <= VK_F12) return static_cast<SDL_Keycode>(SDLK_F1 + key - VK_F1);
  if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9) return static_cast<SDL_Keycode>(SDLK_KP_1 - 1 + key - VK_NUMPAD0);
  switch (key) {
    case VK_BACK: return SDLK_BACKSPACE;
    case VK_TAB: return SDLK_TAB;
    case VK_RETURN: return SDLK_RETURN;
    case VK_SHIFT: case VK_LSHIFT: return SDLK_LSHIFT;
    case VK_RSHIFT: return SDLK_RSHIFT;
    case VK_CONTROL: case VK_LCONTROL: return SDLK_LCTRL;
    case VK_RCONTROL: return SDLK_RCTRL;
    case VK_MENU: case VK_LMENU: return SDLK_LALT;
    case VK_RMENU: return SDLK_RALT;
    case VK_PAUSE: return SDLK_PAUSE;
    case VK_CAPITAL: return SDLK_CAPSLOCK;
    case VK_ESCAPE: return SDLK_ESCAPE;
    case VK_SPACE: return SDLK_SPACE;
    case VK_PRIOR: return SDLK_PAGEUP;
    case VK_NEXT: return SDLK_PAGEDOWN;
    case VK_END: return SDLK_END;
    case VK_HOME: return SDLK_HOME;
    case VK_LEFT: return SDLK_LEFT;
    case VK_UP: return SDLK_UP;
    case VK_RIGHT: return SDLK_RIGHT;
    case VK_DOWN: return SDLK_DOWN;
    case VK_SNAPSHOT: return SDLK_PRINTSCREEN;
    case VK_INSERT: return SDLK_INSERT;
    case VK_DELETE: return SDLK_DELETE;
    case VK_HELP: return SDLK_HELP;
    case VK_LWIN: return SDLK_LGUI;
    case VK_RWIN: return SDLK_RGUI;
    case VK_APPS: return SDLK_APPLICATION;
    case VK_NUMLOCK: return SDLK_NUMLOCKCLEAR;
    case VK_SCROLL: return SDLK_SCROLLLOCK;
    default: break;
  }
  switch (key) {
    case VK_OEM_1: return SDLK_SEMICOLON;
    case VK_OEM_PLUS: return SDLK_EQUALS;
    case VK_OEM_COMMA: return SDLK_COMMA;
    case VK_OEM_MINUS: return SDLK_MINUS;
    case VK_OEM_PERIOD: return SDLK_PERIOD;
    case VK_OEM_2: return SDLK_SLASH;
    case VK_OEM_3: return SDLK_GRAVE;
    case VK_OEM_4: return SDLK_LEFTBRACKET;
    case VK_OEM_5: return SDLK_BACKSLASH;
    case VK_OEM_6: return SDLK_RIGHTBRACKET;
    case VK_OEM_7: return SDLK_APOSTROPHE;
    default: return SDLK_UNKNOWN;
  }
}

} // namespace gt4::host

SHORT GetAsyncKeyState(int key) {
  if (gt4::host::menu_keyboard_focus()) return 0;  // the settings window has the keyboard
  static SDL_Scancode scancodes[256] = {};
  static bool mapped = false;
  if (!mapped) {
    for (int vk = 0; vk < 256; ++vk) {
      const SDL_Keycode code = gt4::host::key_of(vk);
      scancodes[vk] = code != SDLK_UNKNOWN ? SDL_GetScancodeFromKey(code, nullptr) : SDL_SCANCODE_UNKNOWN;
    }
    mapped = true;
  }
  if (key < 0 || key > 0xFF || scancodes[key] == SDL_SCANCODE_UNKNOWN) return 0;
  const bool *keyboard = SDL_GetKeyboardState(nullptr);
  return keyboard != nullptr && keyboard[scancodes[key]] ? static_cast<SHORT>(0x8000) : 0;
}
