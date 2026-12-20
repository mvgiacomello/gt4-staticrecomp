#pragma once

// The host menu's hold on the frame clock: pause and speed. Nothing changes unless the host sets them;
// the values are atomics because the menu runs on the window thread.

#include <atomic>
#include <cstdint>

namespace gt4::pacing {

inline std::atomic<bool> control_paused{false};
inline std::atomic<int> control_speed_percent{100};  // 0 runs unpaced

namespace detail {
inline std::atomic<std::int64_t> applied_offset{0};
inline std::atomic<std::int64_t> last_target{0};
inline std::atomic<int> applied_percent{100};
inline std::atomic<bool> applied_paused{false};

inline double scale(int percent) { return 100.0 / static_cast<double>(percent); }
} // namespace detail

inline void set_control_paused(bool paused) { control_paused.store(paused); }
inline void set_control_speed_percent(int percent) { control_speed_percent.store(percent); }

// The real-time tick at which the emulated `target` tick is due. Targets are scaled by the speed and
// shifted by a constant that is re-based when the speed changes or the pause ends, so that the next
// frame is due one scaled interval after that moment and the caller's own pacing continues unchanged.
inline std::int64_t control_target(std::int64_t target, std::int64_t now) {
  const int percent = control_speed_percent.load();
  const double s = detail::scale(percent);
  const std::int64_t last = detail::last_target.load();
  const bool rebase = percent != detail::applied_percent.load() || detail::applied_paused.load();
  if (rebase)
    detail::applied_offset.store(now - static_cast<std::int64_t>(static_cast<double>(last) * s));
  detail::applied_percent.store(percent);
  detail::applied_paused.store(false);
  detail::last_target.store(target);
  return static_cast<std::int64_t>(static_cast<double>(target) * s) + detail::applied_offset.load();
}

} // namespace gt4::pacing
