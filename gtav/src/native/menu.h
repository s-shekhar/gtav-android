// Settings menu of the native renderer: Esc opens it over the game (Dear ImGui, drawn by the
// backend into the swap chain). Input arrives from the window thread (SDL event watch / WndProc)
// and is queued; the render thread builds the UI once per presented frame.
#pragma once

#include <cstdint>
#include <string>

struct ImDrawData;

// The controller chords that open the settings and the trainer page, as the menu names them (renderer.cpp
// reads the pad to match: Android uses the stick clicks, the rest the Back button).
#ifdef __ANDROID__
#define GTAV_SETTINGS_COMBO "LB + L3"
#define GTAV_TRAINER_COMBO "RB + R3"
#else
#define GTAV_SETTINGS_COMBO "RB + Back"
#define GTAV_TRAINER_COMBO "LB + Back"
#endif

namespace gtav::native::menu {

// Window thread. Coordinates are window pixels; buttons 0 left, 1 right, 2 middle.
void OnEscape();
// GTAV_TRAINER_COMBO: opens the menu on the trainer page, or closes it when that page is showing.
void OnTrainerToggle();
bool IsOpen();
void OnMouseMove(float x, float y);
void OnMouseButton(int button, bool down);
void OnMouseWheel(float dy);
enum class Key { kUp, kDown, kLeft, kRight, kEnter, kSpace, kTab };
void OnKey(Key key, bool down);
// A message shown on screen for `seconds` (any thread).
void SetNotice(const std::string& text, double seconds);
// F11 / Alt+Enter: flips gtav_fullscreen and saves it (the renderer applies it next frame).
void ToggleFullscreen();

// Applies gtav_settings.ini (next to the exe) over the command line. Once, before the first frame.
void LoadSettings();

// Render thread: sets one of the menu's settings as its controls do (logs/menu_set test hook).
void TestSet(const std::string& name, const std::string& value);

// Render thread. Builds the menu for a display of w x h pixels when it is open; null when closed.
// `fps` is the presented rate over the last second, `frame_ms` the average time per frame.
// `pending_shaders`: shaders still compiling (first launch); shown as a status line while non-zero.
ImDrawData* Frame(uint32_t w, uint32_t h, uint32_t fps, double frame_ms, uint32_t pending_shaders = 0);

// The font atlas (RGBA8) for the backend's upload; true once, the first time the menu opens.
bool TakeFontAtlas(const uint8_t** pixels, int* width, int* height);
void SetFontTexture(uint32_t descriptor);

}  // namespace gtav::native::menu
