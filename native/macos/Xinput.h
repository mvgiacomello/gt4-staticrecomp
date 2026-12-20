// Port (macOS): stands for the XInput header of the runtime's host layer. Only the data types and constants
// are used on macOS (the controller path is SDL3); the two functions report that no XInput device exists.
#pragma once

#include "win_types.h"

struct XINPUT_GAMEPAD { WORD wButtons; BYTE bLeftTrigger, bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; };
struct XINPUT_STATE { DWORD dwPacketNumber; XINPUT_GAMEPAD Gamepad; };
struct XINPUT_VIBRATION { WORD wLeftMotorSpeed, wRightMotorSpeed; };
struct XINPUT_CAPABILITIES { BYTE Type, SubType; WORD Flags; XINPUT_GAMEPAD Gamepad; };
struct _XINPUT_FEEDBACK_HEADER { DWORD dwReportType, dwSize; HANDLE hEvent; };
union XINPUT_FEEDBACK { struct { _XINPUT_FEEDBACK_HEADER Header; WORD LeftMotorSpeed, RightMotorSpeed; } Rumble; };

#define XINPUT_GAMEPAD_DPAD_UP 0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN 0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT 0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x0008
#define XINPUT_GAMEPAD_START 0x0010
#define XINPUT_GAMEPAD_BACK 0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB 0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER 0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_A 0x1000
#define XINPUT_GAMEPAD_B 0x2000
#define XINPUT_GAMEPAD_X 0x4000
#define XINPUT_GAMEPAD_Y 0x8000
#define XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE 7849
#define XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE 8689
#define XINPUT_GAMEPAD_MAX_TRIGGER_THRESHOLD 255

DWORD XInputGetState(DWORD user_index, XINPUT_STATE *state);
DWORD XInputSetState(DWORD user_index, XINPUT_VIBRATION *vibration);
DWORD XInputGetCapabilities(DWORD user_index, DWORD flags, XINPUT_CAPABILITIES *capabilities);
void XInputEnable(BOOL enable);
