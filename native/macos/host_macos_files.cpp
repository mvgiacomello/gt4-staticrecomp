// Port (macOS): files, events and the process queries of the system interface.
#include "host_macos_state.hpp"

#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <thread>
#include <unistd.h>

namespace gt4::host {

static DWORD attributes_of(int failed, const struct stat &status) {
  return failed ? INVALID_FILE_ATTRIBUTES : S_ISDIR(status.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

static HANDLE open_file(const std::string &path, DWORD access, DWORD share, DWORD disposition) {
  int flags = (access & GENERIC_READ) && (access & GENERIC_WRITE) ? O_RDWR : (access & GENERIC_WRITE) ? O_WRONLY : O_RDONLY;
  switch (disposition) {
    case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
    case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
    case OPEN_ALWAYS: flags |= O_CREAT; break;
    case TRUNCATE_EXISTING: flags |= O_TRUNC; break;
    default: break;
  }
  const int descriptor = open(path.c_str(), flags, 0644);
  if (descriptor < 0) return INVALID_HANDLE_VALUE;
  // Without sharing the file is exclusive: a second holder fails, as on Windows.
  if (share == 0 && flock(descriptor, LOCK_EX | LOCK_NB) != 0) {
    close(descriptor);
    errno = EACCES;
    return INVALID_HANDLE_VALUE;
  }
  file_descriptors.insert(descriptor);
  return reinterpret_cast<HANDLE>(static_cast<INT_PTR>(descriptor));
}

static void filetime(FILETIME &time, const struct timespec &stamp) {
  const std::uint64_t ticks = (static_cast<std::uint64_t>(stamp.tv_sec) + 11644473600ull) * 10000000ull +
                              static_cast<std::uint64_t>(stamp.tv_nsec) / 100;
  time.dwLowDateTime = static_cast<DWORD>(ticks);
  time.dwHighDateTime = static_cast<DWORD>(ticks >> 32);
}

} // namespace gt4::host

HANDLE CreateFileW(LPCWSTR name, DWORD access, DWORD share, LPVOID, DWORD disposition, DWORD, HANDLE) {
  return gt4::host::open_file(gt4::host::wide_to_utf8(name), access, share, disposition);
}

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, LPVOID, DWORD disposition, DWORD, HANDLE) {
  return gt4::host::open_file(name != nullptr ? name : "", access, share, disposition);
}

BOOL CloseHandle(HANDLE object) {
  const auto descriptor = static_cast<int>(reinterpret_cast<INT_PTR>(object));
  if (gt4::host::file_descriptors.erase(descriptor) != 0) close(descriptor);
  return TRUE;
}

DWORD GetLastError() { return gt4::host::lock_error != 0 ? gt4::host::lock_error : static_cast<DWORD>(errno); }

BOOL LockFileEx(HANDLE file, DWORD flags, DWORD, DWORD, DWORD, OVERLAPPED *) {
  gt4::host::lock_error = 0;
  int operation = LOCK_EX;
  if (flags & LOCKFILE_FAIL_IMMEDIATELY) operation |= LOCK_NB;
  if (flock(static_cast<int>(reinterpret_cast<INT_PTR>(file)), operation) == 0) return TRUE;
  gt4::host::lock_error = errno == EWOULDBLOCK ? ERROR_LOCK_VIOLATION : static_cast<DWORD>(errno);
  return FALSE;
}

DWORD GetFileAttributesW(LPCWSTR name) {
  struct stat status {};
  return gt4::host::attributes_of(stat(gt4::host::wide_to_utf8(name).c_str(), &status), status);
}

DWORD GetFileAttributesA(LPCSTR name) {
  struct stat status {};
  return gt4::host::attributes_of(stat(name, &status), status);
}

BOOL GetFileAttributesExW(LPCWSTR name, int, WIN32_FILE_ATTRIBUTE_DATA *data) {
  return GetFileAttributesExA(gt4::host::wide_to_utf8(name).c_str(), data);
}

BOOL GetFileAttributesExA(LPCSTR name, WIN32_FILE_ATTRIBUTE_DATA *data) {
  struct stat status {};
  if (stat(name, &status) != 0) return FALSE;
  data->dwFileAttributes = S_ISDIR(status.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
  gt4::host::filetime(data->ftLastWriteTime, status.st_mtimespec);
  gt4::host::filetime(data->ftCreationTime, status.st_ctimespec);
  gt4::host::filetime(data->ftLastAccessTime, status.st_atimespec);
  data->nFileSizeLow = static_cast<DWORD>(status.st_size);
  data->nFileSizeHigh = static_cast<DWORD>(static_cast<std::uint64_t>(status.st_size) >> 32);
  return TRUE;
}

HANDLE CreateEventW(LPVOID, BOOL manual_reset, BOOL initial, LPCWSTR) {
  auto *event = new gt4::host::Event();
  event->manual_reset = manual_reset != FALSE;
  event->signaled = initial != FALSE;
  return event;
}

BOOL SetEvent(HANDLE handle) {
  auto *event = static_cast<gt4::host::Event *>(handle);
  std::lock_guard<std::mutex> lock(event->mutex);
  event->signaled = true;
  event->changed.notify_all();
  return TRUE;
}

BOOL ResetEvent(HANDLE handle) {
  auto *event = static_cast<gt4::host::Event *>(handle);
  std::lock_guard<std::mutex> lock(event->mutex);
  event->signaled = false;
  return TRUE;
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds) {
  auto *event = static_cast<gt4::host::Event *>(handle);
  if (event->timer) {  // a waitable timer: the wait ends at the time that was set
    std::this_thread::sleep_until(event->deadline);
    return WAIT_OBJECT_0;
  }
  std::unique_lock<std::mutex> lock(event->mutex);
  const bool timed = milliseconds != INFINITE;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
  while (!event->signaled) {
    if (timed) {
      if (event->changed.wait_until(lock, deadline) == std::cv_status::timeout && !event->signaled) return WAIT_TIMEOUT;
    } else {
      event->changed.wait(lock);
    }
  }
  if (!event->manual_reset) event->signaled = false;
  return WAIT_OBJECT_0;
}

HANDLE GetCurrentProcess() { return reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(1)); }
DWORD GetCurrentProcessId() { return static_cast<DWORD>(getpid()); }
HANDLE GetCurrentThread() { return reinterpret_cast<HANDLE>(pthread_mach_thread_np(pthread_self())); }
DWORD GetCurrentThreadId() { return static_cast<DWORD>(pthread_mach_thread_np(pthread_self())); }
DWORD GetWindowThreadProcessId(HWND, DWORD *process) { if (process != nullptr) *process = GetCurrentProcessId(); return GetCurrentThreadId(); }
DWORD GetProcessIdOfThread(HANDLE thread) { return thread != nullptr ? GetCurrentProcessId() : 0; }
HANDLE OpenThread(DWORD, BOOL, DWORD) { return nullptr; }
HANDLE OpenProcess(DWORD, BOOL, DWORD) { return nullptr; }
BOOL QueryFullProcessImageNameW(HANDLE, DWORD, LPWSTR, DWORD *) { return FALSE; }
BOOL GetThreadContext(HANDLE, CONTEXT *) { return FALSE; }
PRUNTIME_FUNCTION RtlLookupFunctionEntry(DWORD64, DWORD64 *, LPVOID *) { return nullptr; }
void RtlVirtualUnwind(DWORD, DWORD64, DWORD64, PRUNTIME_FUNCTION, CONTEXT *, LPVOID *, DWORD64 *, LPVOID) {}
BOOL GetThreadTimes(HANDLE, FILETIME *, FILETIME *, FILETIME *, FILETIME *) { return FALSE; }
