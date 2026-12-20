#pragma once

// The macOS port's settings window (Dear ImGui in its own SDL window): the presentation choices, pause and
// speed, volume, the switches that need a restart, and the places the files live. Cmd+, opens and closes it.

#include <atomic>
#include <cstdint>

#include <SDL3/SDL_events.h>

namespace gt4::host {

// Returns true when the event was consumed by the settings window (its hotkeys, or anything while it is
// open). Called for every SDL event before the game sees it.
bool menu_handle_event(const SDL_Event &event);

// Draws the settings window when it is open and 1/60 s passed since the last draw. Call on the window
// thread between frames.
void menu_frame();

// True while the settings window is open and has the keyboard: the game's key state reads as released.
bool menu_keyboard_focus();

// Before the game reads its switches: the saved values that are not already in the environment become
// environment variables. A no-op without a settings file.
void menu_apply_settings_at_start(int argc, char **argv);

void set_master_volume(float volume);  // defined with the audio host (0..1)
extern std::atomic<float> g_master_volume;

} // namespace gt4::host
