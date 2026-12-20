// Port (macOS): RetroAchievements are not available in the macOS port yet. The game calls four functions
// of achievements.hpp; they are answered here as a signed-out player would be, and nothing else runs. The
// implementation of the Windows build (achievements*.cpp, WinHTTP) is unchanged for Windows.
#include "achievements.hpp"

namespace gt4::achievements {

void initialize(HWND, const uint8_t *, size_t, const uint8_t *, size_t) {}
void on_vblank(HWND, const uint8_t *, size_t, const uint8_t *, size_t) {}
void on_window_pos_changed(HWND) {}
void shutdown() {}

} // namespace gt4::achievements
