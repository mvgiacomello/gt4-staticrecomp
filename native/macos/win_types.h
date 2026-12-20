// Port (macOS): integer, character and handle types and the structures of the system interface.
// Included by macos/windows.h; see the comment there.
#pragma once

#include <cstdint>
#include <cstddef>

#define WINAPI
#define CALLBACK
#define APIENTRY
#define TRUE 1
#define FALSE 0
typedef std::int8_t INT8;
typedef std::uint8_t UINT8, BYTE;
typedef std::int16_t INT16, SHORT;
typedef std::uint16_t UINT16, USHORT, WORD, ATOM;
typedef int INT, LONG, LONG32, INT32, BOOL, HRESULT;
typedef unsigned int UINT, ULONG, ULONG32, UINT32, DWORD, COLORREF;
typedef std::int64_t INT64, LONGLONG, LONG64;
typedef std::uint64_t UINT64, ULONGLONG, ULONG64, DWORD64, QWORD;
typedef std::intptr_t INT_PTR, LONG_PTR, LPARAM, LRESULT;
typedef std::uintptr_t UINT_PTR, ULONG_PTR, DWORD_PTR, WPARAM;
typedef char CHAR, *PSTR, *LPSTR;
typedef const char *LPCSTR, *PCSTR;
typedef wchar_t WCHAR, *LPWSTR, *PWSTR;
typedef const wchar_t *LPCWSTR, *PCWSTR;
typedef void *HANDLE;
typedef HANDLE HWND, HINSTANCE, HMODULE, HMONITOR, HDC, HGLRC, HICON, HCURSOR, HBRUSH, HMENU, HFONT, HLOCAL, HGLOBAL, HGDIOBJ, HBITMAP;
typedef HANDLE *PHANDLE, *LPHANDLE;
typedef DWORD *LPDWORD;
typedef BOOL *LPBOOL;
typedef void *LPVOID;
typedef void *PVOID;
typedef const void *LPCVOID;
typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef void *FARPROC;

struct RECT { LONG left, top, right, bottom; };
struct POINT { LONG x, y; };
struct SIZE { LONG cx, cy; };
struct MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; };
struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct WINDOWPOS { HWND hwnd; HWND hwndInsertAfter; int x, y, cx, cy; UINT flags; };
struct MONITORINFO { DWORD cbSize; RECT rcMonitor; RECT rcWork; DWORD dwFlags; };
struct MONITORINFOEXW : MONITORINFO { WCHAR szDevice[32]; };
struct WNDCLASSW { UINT style; WNDPROC lpfnWndProc; int cbClsExtra; int cbWndExtra; HINSTANCE hInstance; HICON hIcon;
                    HCURSOR hCursor; HBRUSH hbrBackground; LPCWSTR lpszMenuName; LPCWSTR lpszClassName; };
struct WIN32_FILE_ATTRIBUTE_DATA { DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
                                   DWORD nFileSizeHigh, nFileSizeLow; };
struct CONTEXT {
  DWORD64 Rip, Rsp;
  DWORD ContextFlags;
};
typedef DWORD_PTR *PRUNTIME_FUNCTION;  // a pointer here: the stack unwinding of Windows has no macOS form
typedef RECT *LPRECT;
typedef HANDLE DPI_AWARENESS_CONTEXT;
union LARGE_INTEGER { struct { DWORD LowPart; LONG HighPart; }; LONGLONG QuadPart; };
struct OVERLAPPED { ULONG_PTR Internal, InternalHigh; union { struct { DWORD Offset, OffsetHigh; }; PVOID Pointer; } DUMMYUNIONNAME; HANDLE hEvent; };
struct SECURITY_ATTRIBUTES { DWORD nLength; LPVOID lpSecurityDescriptor; BOOL bInheritHandle; };  // named by the Vulkan headers

// Audio output: a block queued in order; an event reports a played block.
typedef UINT MMRESULT;
typedef HANDLE HWAVEOUT;
struct WAVEFORMATEX { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; };
struct WAVEHDR { LPSTR lpData; DWORD dwBufferLength, dwBytesRecorded; DWORD_PTR dwUser; DWORD dwFlags, dwLoops; struct WAVEHDR *lpNext; DWORD_PTR reserved; };
typedef BOOL (CALLBACK *MONITORENUMPROC)(HMONITOR, HDC, RECT *, LPARAM);
typedef BOOL (CALLBACK *WNDENUMPROC)(HWND, LPARAM);
