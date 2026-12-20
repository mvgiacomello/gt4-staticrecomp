// Port (macOS): stands for the multimedia timer header of the runtime's host layer; the clock is the
// same monotonic clock as GetTickCount64 and the period requests are not needed on macOS.
#pragma once

#include "win_types.h"

typedef UINT MMRESULT;

#define TIMERR_NOERROR 0

DWORD timeGetTime();
MMRESULT timeBeginPeriod(UINT period);
MMRESULT timeEndPeriod(UINT period);
