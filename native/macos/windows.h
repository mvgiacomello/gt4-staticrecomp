// Port (macOS): stands in for the Windows SDK headers of the runtime's host layer on macOS (see win_types.h,
// win_constants.h, win_keys.h, win_functions.h and host_macos.cpp). The macOS build resolves <windows.h> here.
#pragma once

// The program keeps its own entry point (the game defines main itself).
#define SDL_MAIN_HANDLED 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "win_functions.h"
