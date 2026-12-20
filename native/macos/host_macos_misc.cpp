// Port (macOS): the controller and multimedia timer functions of the two headers the host layer includes.
// The controller path of the game on macOS is SDL3 (GT4_INPUT=sdl, the default); XInput reports no device.
#include "win_functions.h"
#include "Xinput.h"
#include "mmsystem.h"

DWORD XInputGetState(DWORD, XINPUT_STATE *) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD XInputSetState(DWORD, XINPUT_VIBRATION *) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD XInputGetCapabilities(DWORD, DWORD, XINPUT_CAPABILITIES *) { return ERROR_DEVICE_NOT_CONNECTED; }
void XInputEnable(BOOL) {}
DWORD timeGetTime() { return static_cast<DWORD>(GetTickCount64()); }
MMRESULT timeBeginPeriod(UINT) { return TIMERR_NOERROR; }
MMRESULT timeEndPeriod(UINT) { return TIMERR_NOERROR; }
