// The macOS port's settings window: a small key/value store saved beside the memory card, applied to the
// environment at start, and a Dear ImGui window for the choices that change while the game runs.
#include "host_macos_menu.hpp"

#include <SDL3/SDL.h>

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include "../native_vulkan.hpp"
#include "../pacing_control.hpp"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace gt4::host {
namespace {

fs::path settings_path() {
  const char *home = std::getenv("HOME");
  return fs::path(home ? home : ".") / "Library" / "Application Support" / "GT4Recomp" / "settings.ini";
}

// Saved name/value pairs in file order.
std::vector<std::pair<std::string, std::string>> &store() {
  static std::vector<std::pair<std::string, std::string>> instance;
  return instance;
}

std::string saved(const char *key, const std::string &fallback = std::string()) {
  for (const auto &[name, value] : store())
    if (name == key) return value;
  return fallback;
}

void write_store() {
  std::error_code error;
  fs::create_directories(settings_path().parent_path(), error);
  std::ofstream out(settings_path());
  for (const auto &[name, value] : store())
    if (!value.empty()) out << name << " = " << value << '\n';
}

void save(const char *key, const std::string &value) {
  for (auto &[name, existing] : store())
    if (name == key) { existing = value; write_store(); return; }
  store().emplace_back(key, value);
  write_store();
}

void load() {
  std::ifstream in(settings_path());
  std::string line;
  while (std::getline(in, line)) {
    const auto equal = line.find('=');
    if (equal == std::string::npos) continue;
    std::string name = line.substr(0, equal), value = line.substr(equal + 1);
    while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.pop_back();
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t')) value.erase(value.begin());
    if (!name.empty() && name[0] != '#' && !value.empty()) save(name.c_str(), value);
  }
}

// ----------------------------------------------------------------------------- the window

struct Ui {
  SDL_Window *window = nullptr;
  SDL_Renderer *renderer = nullptr;
  ImGuiContext *context = nullptr;
  bool open = false;
  bool restart_needed = false;
  Uint64 last_draw = 0;
};
std::atomic<Ui *> g_ui{nullptr};
int g_argc = 0;
char **g_argv = nullptr;

bool keyboard_focus() {
  Ui *ui = g_ui.load();
  return ui && ui->open && (SDL_GetWindowFlags(ui->window) & SDL_WINDOW_INPUT_FOCUS) != 0;
}

void open_window(Ui &ui) {
  if (!ui.window) {
    ui.window = SDL_CreateWindow("GT4 4 — settings", 600, 520,
                                 SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!ui.window) { std::fprintf(stderr, "[menu] window: %s\n", SDL_GetError()); return; }
    ui.renderer = SDL_CreateRenderer(ui.window, nullptr);
    if (!ui.renderer) {
      std::fprintf(stderr, "[menu] renderer: %s\n", SDL_GetError());
      SDL_DestroyWindow(ui.window);
      ui.window = nullptr;
      return;
    }
    ImGui::CreateContext();
    ui.context = ImGui::GetCurrentContext();
    ImGui::StyleColorsDark();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplSDL3_InitForSDLRenderer(ui.window, ui.renderer);
    ImGui_ImplSDLRenderer3_Init(ui.renderer);
  }
  SDL_ShowWindow(ui.window);
  SDL_RaiseWindow(ui.window);
  ui.open = true;
}

void close_window(Ui &ui) {
  if (!ui.open) return;
  ui.open = false;
  SDL_HideWindow(ui.window);
}

// ----------------------------------------------------------------------------- widgets

void hint_restart(Ui &ui) {
  ui.restart_needed = true;
  ImGui::SameLine();
  ImGui::TextDisabled("next launch");
}

int index_of(const std::string &value, const std::vector<const char *> &values) {
  for (std::size_t i = 0; i < values.size(); ++i)
    if (value == values[i]) return static_cast<int>(i);
  return -1;
}

// One row of radio buttons: true when the choice changed. `live` choices apply at once, the others at
// the next launch.
bool choice(Ui &ui, const char *key, const char *label, const std::vector<const char *> &values,
           const std::string &current, bool live) {
  int selected = index_of(current, values);
  bool changed = false;
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) ImGui::SameLine();
    if (ImGui::RadioButton(values[i], selected == static_cast<int>(i)) && selected != static_cast<int>(i)) {
      save(key, values[i]);
      changed = true;
      if (!live) hint_restart(ui);
    }
  }
  if (live && changed) {
    ImGui::SameLine();
    ImGui::TextDisabled("applied");
  }
  ImGui::TextDisabled("%s", label);
  return changed;
}

// A text field for a switch that applies at the next launch.
void text_switch(Ui &ui, const char *name, const char *meaning, float width = 90.0f) {
  char buffer[160] = {};
  std::snprintf(buffer, sizeof buffer, "%s", saved(name).c_str());
  ImGui::SetNextItemWidth(width);
  if (ImGui::InputText(name, buffer, sizeof buffer)) {
    if (ImGui::IsItemDeactivatedAfterEdit()) {
      save(name, buffer);
      hint_restart(ui);
    }
  }
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", meaning);
}

void live_presentation() {
  const bool sharp = saved("GT4_PRESENT_FILTER", "sharp") == "sharp";
  const bool blend = saved("GT4_PRESENT_DEINTERLACE", "blend") == "blend";
  gt4::vulkan::set_presentation(sharp ? gt4::vulkan::PresentFilter::sharp : gt4::vulkan::PresentFilter::nearest,
                                blend ? gt4::vulkan::Deinterlace::blend : gt4::vulkan::Deinterlace::off);
}

} // namespace

bool menu_handle_event(const SDL_Event &event) {
  Ui *ui = g_ui.load();
  const bool hotkey = event.type == SDL_EVENT_KEY_DOWN && (event.key.mod & SDL_KMOD_GUI) &&
                     event.key.key == SDLK_COMMA;
  if (!ui) {
    if (!hotkey) return false;
    load();
    Ui *created = new Ui();
    g_ui.store(created);
    open_window(*created);
    live_presentation();
    return true;
  }
  if (hotkey) {
    if (ui->open) close_window(*ui); else open_window(*ui);
    return true;
  }
  if (!ui->open) return false;
  if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
    close_window(*ui);
    return true;
  }
  return ImGui_ImplSDL3_ProcessEvent(&event);
}

bool menu_keyboard_focus() { return keyboard_focus(); }

void menu_frame() {
  Ui *ui = g_ui.load();
  if (!ui && std::getenv("GT4_MENU_OPEN")) {  // opens at the first frame (a check for scripted runs)
    load();
    ui = new Ui();
    g_ui.store(ui);
    open_window(*ui);
    live_presentation();
  }
  if (!ui || !ui->open || !ui->renderer) return;
  const Uint64 now = SDL_GetTicks();
  if (now - ui->last_draw < 15) return;
  ui->last_draw = now;
  ImGui_ImplSDL3_NewFrame();
  ImGui_ImplSDLRenderer3_NewFrame();
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(60, 60), ImGuiCond_FirstUseEver);
  ImGui::Begin("GT4 4", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
  if (ImGui::BeginTabBar("tabs", ImGuiTabBarFlags_FittingPolicyScroll)) {
    if (ImGui::BeginTabItem("Picture")) {
      ImGui::TextUnformatted("Stretch to the window");
      ImGui::Indent();
      const bool filter = choice(*ui, "GT4_PRESENT_FILTER",
                                 "sharp doubles the frame exactly, then stretches; nearest stretches once",
                                 {"nearest", "sharp"}, saved("GT4_PRESENT_FILTER", "sharp"), true);
      ImGui::Unindent();
      ImGui::TextUnformatted("Flicker (the game draws two alternating fields)");
      ImGui::Indent();
      const bool blend = choice(*ui, "GT4_PRESENT_DEINTERLACE",
                                "blend averages two fields (a calm picture); off shows each field as it comes",
                                {"off", "blend"}, saved("GT4_PRESENT_DEINTERLACE", "blend"), true);
      ImGui::Unindent();
      if (filter || blend) live_presentation();
      ImGui::SeparatorText("Next launch");
      ImGui::TextUnformatted("Aspect");
      ImGui::SameLine();
      text_switch(*ui, "GT4_DISPLAY_ASPECT", "auto, 16:9, 4:3 or W:H", 120.0f);
      ImGui::TextUnformatted("Wide");
      ImGui::SameLine();
      text_switch(*ui, "GT4_FORCE_WIDESCREEN", "1 forces 16:9, 0 forces 4:3, empty: the game's choice", 60.0f);
      ImGui::SameLine();
      ImGui::TextUnformatted("480p");
      ImGui::SameLine();
      text_switch(*ui, "GT4_FORCE_480P", "1 forces the 480p video mode", 60.0f);
      ImGui::TextUnformatted("Full screen");
      ImGui::SameLine();
      text_switch(*ui, "GT4_FULLSCREEN", "1 starts full screen, empty: in a window", 60.0f);
      ImGui::SameLine();
      ImGui::TextUnformatted("Output size");
      ImGui::SameLine();
      text_switch(*ui, "GT4_OUTPUT_SIZE", "WxH the frame is composed for; empty follows the display", 120.0f);
      ImGui::TextUnformatted("Present mode");
      ImGui::SameLine();
      text_switch(*ui, "GT4_PRESENT_MODE", "fifo or immediate", 120.0f);
      ImGui::SameLine();
      ImGui::TextUnformatted("Frame skip");
      ImGui::SameLine();
      text_switch(*ui, "GT4_FRAME_SKIP", "1 lets the host skip presentations of unchanged frames", 60.0f);
      ImGui::EndTabItem();
    }    if (ImGui::BeginTabItem("Speed")) {
      bool paused = gt4::pacing::control_paused.load();
      if (ImGui::Checkbox("Pause", &paused)) gt4::pacing::set_control_paused(paused);
      const int speed = gt4::pacing::control_speed_percent.load();
      for (const int percent : {50, 100, 200}) {
        char label[8];
        std::snprintf(label, sizeof label, "%d", percent);
        if (ImGui::RadioButton(label, speed == percent)) gt4::pacing::set_control_speed_percent(percent);
        ImGui::SameLine();
      }
      if (ImGui::RadioButton("unpaced", speed <= 0)) gt4::pacing::set_control_speed_percent(0);
      ImGui::TextUnformatted("Frame pacing");
      ImGui::SameLine();
      text_switch(*ui, "GT4_PACING", "paced (the game's own rate) or unpaced, at the next launch", 120.0f);
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Sound")) {
      float volume = g_master_volume.load();
      if (ImGui::SliderFloat("Volume", &volume, 0.0f, 1.0f, "%.0f")) {
        set_master_volume(volume);
        char text[16];
        std::snprintf(text, sizeof text, "%.2f", volume);
        save("Port.Volume", text);
      }
      ImGui::TextUnformatted("Latency, milliseconds (next launch)");
      ImGui::SameLine();
      text_switch(*ui, "GT4_AUDIO_LATENCY_MS", "smaller is sooner; too small breaks the sound", 80.0f);
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem("Files and controls")) {
      ImGui::TextUnformatted("Bindings file");
      ImGui::SameLine();
      text_switch(*ui, "GT4_CONTROLS_FILE", "path of the keyboard and gamepad bindings", 330.0f);
      ImGui::TextUnformatted("Record the buttons pressed to");
      ImGui::SameLine();
      text_switch(*ui, "GT4_INPUT_RECORD", "path: writes a file you can replay later", 330.0f);
      ImGui::TextUnformatted("Replay the buttons from");
      ImGui::SameLine();
      text_switch(*ui, "GT4_INPUT_REPLAY", "path: plays a recorded file instead of the keyboard", 330.0f);
      ImGui::SeparatorText("This port");
      std::string file = settings_path().string();
      ImGui::TextUnformatted("Settings are kept in");
      ImGui::SameLine();
      ImGui::TextUnformatted(file.c_str());
      if (ImGui::Button("Reveal in Finder")) {
        std::string command = "open \"" + settings_path().parent_path().string() + "\"";
        std::system(command.c_str());
      }
      if (ui->restart_needed) {
        ImGui::SeparatorText("Some choices apply at the next launch");
        if (ImGui::Button("Restart now") && g_argv)
          execv(g_argv[0], g_argv);
        ImGui::SameLine();
        if (ImGui::Button("Keep playing")) ui->restart_needed = false;
      }
      ImGui::EndTabItem();
    }
  }
  ImGui::EndTabBar();
  ImGui::End();
  ImGui::Render();
  SDL_SetRenderDrawColor(ui->renderer, 24, 24, 28, 255);
  SDL_RenderClear(ui->renderer);
  ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), ui->renderer);
  SDL_RenderPresent(ui->renderer);
}

void menu_apply_settings_at_start(int argc, char **argv) {
  g_argc = argc;
  g_argv = argv;
  load();
  for (const auto &[name, value] : store())
    if (std::getenv(name.c_str()) == nullptr) setenv(name.c_str(), value.c_str(), 0);  // a set value wins
  if (const std::string volume = saved("Port.Volume"); !volume.empty())
    g_master_volume.store(std::strtof(volume.c_str(), nullptr));
}

} // namespace gt4::host
