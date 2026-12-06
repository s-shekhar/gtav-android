// The menu's look (Dear ImGui): font, colours, and two widgets the stock set lacks. Settings and trainer pages
// share it, so a page is only ever rows of ToggleRow, Button, slider and CollapsingHeader.
#pragma once

#include <imgui.h>

namespace gtav::native::menu_style {

// The accent (the green of the app icon): checked switches, the active tab, focus.
constexpr ImVec4 kAccent(0.42f, 0.75f, 0.30f, 1.0f);

// The menu's font at `size_px` (Roboto Medium, embedded); the stock bitmap font when it cannot be loaded.
void LoadFont(ImGuiIO& io, float size_px);

// Colours, rounding and spacing, then everything multiplied by `scale`. Once, right after the context is made.
// `touch`: rows and bars a finger can hit (phones).
void ApplyTheme(float scale, bool touch);

// A row as wide as its column with the label on the left and a switch on the right; the whole row is the
// target. Returns true when toggled (and flips *value). For the last item's tooltip, as any widget.
bool ToggleRow(const char* label, bool* value);

// A tab: lit when `active`. Returns true when pressed.
bool PageTab(const char* label, bool active);

}  // namespace gtav::native::menu_style
