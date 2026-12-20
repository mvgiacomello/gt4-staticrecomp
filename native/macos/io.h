// Port (macOS): stands for the low-level file descriptor header of the game's entry point (it uses _fileno).
#pragma once

#include "win_types.h"
#include <cstdio>
#include <unistd.h>

inline int _fileno(FILE *stream) { return fileno(stream); }
inline int _isatty(int descriptor) { return isatty(descriptor); }
inline int _close(int descriptor) { return close(descriptor); }
