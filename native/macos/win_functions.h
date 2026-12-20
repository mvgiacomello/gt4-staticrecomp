// Port (macOS): the system interface the runtime's host layer is written against (one window, its
// messages, keyboard state, cursors, displays, timers, events, files and paths), implemented on macOS in
// host_macos.cpp with SDL3 (windows, events, keyboard, cursor, displays), POSIX and the C library.
// On macOS the build puts this directory ahead of the system include path, so `#include <windows.h>`
// and the other Windows headers resolve here; nothing else is emulated. Windows builds never see it.
#pragma once

#include "win_types.h"
#include "win_constants.h"
#include "win_keys.h"

// Window and message queue.
ATOM RegisterClassW(const WNDCLASSW *window_class);
HWND CreateWindowExW(DWORD extended, LPCWSTR class_name, LPCWSTR title, DWORD style, int x, int y, int width, int height,
                     HWND parent, HMENU menu, HINSTANCE instance, LPVOID parameter);
BOOL DestroyWindow(HWND window);
LRESULT DefWindowProcW(HWND window, UINT message, WPARAM first, LPARAM second);
BOOL PeekMessageW(MSG *message, HWND window, UINT first, UINT last, UINT remove);
BOOL TranslateMessage(const MSG *message);
LRESULT DispatchMessageW(const MSG *message);
void PostQuitMessage(int code);
BOOL PostMessageW(HWND window, UINT message, WPARAM first, LPARAM second);
HWND SetFocus(HWND window);
BOOL SetWindowPos(HWND window, HWND after, int x, int y, int width, int height, UINT flags);
LONG GetWindowLongW(HWND window, int index);
LONG SetWindowLongW(HWND window, int index, LONG value);
BOOL GetWindowRect(HWND window, RECT *rect);
BOOL GetClientRect(HWND window, RECT *rect);
HWND GetForegroundWindow();
HWND GetWindow(HWND window, UINT command);
int GetClassNameW(HWND window, LPWSTR name, int size);
HMONITOR MonitorFromWindow(HWND window, DWORD flags);
BOOL GetMonitorInfoW(HMONITOR monitor, MONITORINFO *info);
BOOL AdjustWindowRectEx(RECT *rect, DWORD style, BOOL menu, DWORD extended);
BOOL SetProcessDPIAware();
HGDIOBJ GetStockObject(int object);
HCURSOR LoadCursorW(HINSTANCE instance, LPCWSTR name);
HICON LoadIconW(HINSTANCE instance, LPCWSTR name);
HCURSOR SetCursor(HCURSOR cursor);
BOOL GetCursorPos(POINT *point);
HWND WindowFromPoint(POINT point);
ULONGLONG GetTickCount64();
void Sleep(DWORD milliseconds);
UINT_PTR SetTimer(HWND window, UINT_PTR id, UINT interval, void *procedure);
BOOL KillTimer(HWND window, UINT_PTR id);

// Keyboard: the state of a virtual key at the last message poll.
SHORT GetAsyncKeyState(int key);

// Modules, files, paths and text.
HMODULE GetModuleHandleW(LPCWSTR name);
FARPROC GetProcAddress(HMODULE module, const char *name);
HMODULE LoadLibraryExW(LPCWSTR name, HANDLE file, DWORD flags);
BOOL FreeLibrary(HMODULE module);
DWORD GetModuleFileNameW(HMODULE module, LPWSTR path, DWORD size);
DWORD GetModuleFileNameA(HMODULE module, LPSTR path, DWORD size);
BOOL SetCurrentDirectoryW(LPCWSTR path);
HANDLE CreateFileW(LPCWSTR name, DWORD access, DWORD share, LPVOID security, DWORD disposition, DWORD flags, HANDLE template_file);
HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, LPVOID security, DWORD disposition, DWORD flags, HANDLE template_file);
BOOL CloseHandle(HANDLE object);
DWORD GetLastError();
DWORD GetFileAttributesW(LPCWSTR name);
DWORD GetFileAttributesA(LPCSTR name);
BOOL GetFileAttributesExW(LPCWSTR name, int level, WIN32_FILE_ATTRIBUTE_DATA *data);
BOOL GetFileAttributesExA(LPCSTR name, WIN32_FILE_ATTRIBUTE_DATA *data);
DWORD GetShortPathNameW(LPCWSTR source, LPWSTR target, DWORD size);
DWORD GetEnvironmentVariableW(LPCWSTR name, LPWSTR value, DWORD size);
DWORD GetEnvironmentVariableA(LPCSTR name, LPSTR value, DWORD size);
int GetACP();
HANDLE GetStdHandle(DWORD handle);
BOOL GetConsoleMode(HANDLE console, DWORD *mode);
DWORD GetConsoleProcessList(DWORD *processes, DWORD count);
int WideCharToMultiByte(UINT page, DWORD flags, LPCWSTR source, int source_size, LPSTR target, int target_size,
                        LPCVOID default_char, BOOL *used_default);
int MultiByteToWideChar(UINT page, DWORD flags, LPCSTR source, int source_size, LPWSTR target, int target_size);

// Events.
HANDLE CreateEventW(LPVOID security, BOOL manual_reset, BOOL initial, LPCWSTR name);
BOOL SetEvent(HANDLE event);
BOOL ResetEvent(HANDLE event);
DWORD WaitForSingleObject(HANDLE event, DWORD milliseconds);

// Processes and threads (the diagnostics of the window code).
HANDLE GetCurrentProcess();
DWORD GetCurrentProcessId();
HANDLE GetCurrentThread();
DWORD GetCurrentThreadId();
DWORD GetWindowThreadProcessId(HWND window, DWORD *process);
DWORD GetProcessIdOfThread(HANDLE thread);
HANDLE OpenThread(DWORD access, BOOL inherit, DWORD thread);
HANDLE OpenProcess(DWORD access, BOOL inherit, DWORD process);
BOOL QueryFullProcessImageNameW(HANDLE process, DWORD flags, LPWSTR name, DWORD *size);
BOOL GetThreadContext(HANDLE thread, CONTEXT *context);
PRUNTIME_FUNCTION RtlLookupFunctionEntry(DWORD64 control_pc, DWORD64 *image_base, LPVOID *history_table);
void RtlVirtualUnwind(DWORD flags, DWORD64 image_base, DWORD64 control_pc, PRUNTIME_FUNCTION function, CONTEXT *context,
                      LPVOID *handler_data, DWORD64 *establisher_frame, LPVOID context_pointers);
BOOL GetThreadTimes(HANDLE thread, FILETIME *created, FILETIME *exited, FILETIME *kernel, FILETIME *user);

// Audio output: a block is prepared, queued, and reported played by the event given to waveOutOpen.
UINT waveOutGetNumDevs();
MMRESULT waveOutOpen(HWAVEOUT *device, UINT id, const WAVEFORMATEX *format, DWORD_PTR event, DWORD reserved, DWORD flags);
MMRESULT waveOutPrepareHeader(HWAVEOUT device, WAVEHDR *header, UINT size);
MMRESULT waveOutUnprepareHeader(HWAVEOUT device, WAVEHDR *header, UINT size);
MMRESULT waveOutWrite(HWAVEOUT device, WAVEHDR *header, UINT size);
MMRESULT waveOutReset(HWAVEOUT device);
MMRESULT waveOutClose(HWAVEOUT device);
MMRESULT waveOutGetErrorTextA(MMRESULT result, LPSTR text, UINT size);
DWORD MsgWaitForMultipleObjects(DWORD count, const HANDLE *handles, BOOL wait_all, DWORD milliseconds, DWORD wake);

// Window, display and thread queries.
BOOL IsWindow(HWND window);
BOOL IsWindowVisible(HWND window);
BOOL IsIconic(HWND window);
BOOL IsHungAppWindow(HWND window);
BOOL EnumWindows(WNDENUMPROC procedure, LPARAM parameter);
HWND FindWindowW(LPCWSTR class_name, LPCWSTR title);
BOOL PtInRect(const RECT *rect, POINT point);
BOOL ScreenToClient(HWND window, POINT *point);
HMONITOR MonitorFromPoint(POINT point, DWORD flags);
BOOL EnumDisplayMonitors(HDC context, const RECT *clip, MONITORENUMPROC procedure, LPARAM parameter);
UINT SetErrorMode(UINT mode);
BOOL GetModuleHandleExW(DWORD flags, LPCWSTR name, HMODULE *module);
DWORD SuspendThread(HANDLE thread);
DWORD ResumeThread(HANDLE thread);
BOOL DuplicateHandle(HANDLE source_process, HANDLE source, HANDLE target_process, HANDLE *target, DWORD access, BOOL inherit, DWORD options);

// Performance counter (nanoseconds) and waitable timers of the frame clock.
BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency);
BOOL QueryPerformanceCounter(LARGE_INTEGER *counter);
HANDLE CreateWaitableTimerExW(LPVOID security, LPCWSTR name, DWORD flags, DWORD access);
BOOL SetWaitableTimer(HANDLE timer, const LARGE_INTEGER *due_time, LONG period, void *completion, LPVOID argument, BOOL resume);
BOOL CancelWaitableTimer(HANDLE timer);

// A region lock on an open file.
BOOL LockFileEx(HANDLE file, DWORD flags, DWORD reserved, DWORD length_low, DWORD length_high, OVERLAPPED *overlapped);

// A message box and the console of the entry point.
int MessageBoxW(HWND window, LPCWSTR text, LPCWSTR caption, UINT type);
int MessageBoxA(HWND window, LPCSTR text, LPCSTR caption, UINT type);
BOOL FreeConsole();
BOOL SetCurrentDirectoryA(LPCSTR path);
