#include "menu_style.h"

#include "menu_font.h"

#include <algorithm>

namespace gtav::native::menu_style {
namespace {

ImVec4 Alpha(ImVec4 color, float alpha) {
  color.w = alpha;
  return color;
}
ImVec4 Brighter(ImVec4 color, float amount) {
  return ImVec4(std::min(1.0f, color.x + amount), std::min(1.0f, color.y + amount), std::min(1.0f, color.z + amount), color.w);
}

}  // namespace

void LoadFont(ImGuiIO& io, float size_px) {
  if (io.Fonts->AddFontFromMemoryCompressedBase85TTF(kRobotoMedium_compressed_data_base85, size_px)) return;
  ImFontConfig config;
  config.SizePixels = size_px;
  io.Fonts->AddFontDefault(&config);
}

void ApplyTheme(float scale, bool touch) {
  ImGuiStyle& style = ImGui::GetStyle();
  ImGui::StyleColorsDark();  // the colours not set below

  const ImVec4 white(1.0f, 1.0f, 1.0f, 1.0f);
  ImVec4* c = style.Colors;
  c[ImGuiCol_Text] = ImVec4(0.93f, 0.94f, 0.95f, 1.0f);
  c[ImGuiCol_TextDisabled] = ImVec4(0.58f, 0.61f, 0.63f, 1.0f);
  c[ImGuiCol_WindowBg] = ImVec4(0.050f, 0.057f, 0.060f, 0.95f);
  c[ImGuiCol_ChildBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  c[ImGuiCol_PopupBg] = ImVec4(0.075f, 0.082f, 0.088f, 0.98f);
  c[ImGuiCol_Border] = Alpha(white, 0.09f);
  c[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  c[ImGuiCol_FrameBg] = Alpha(white, 0.07f);
  c[ImGuiCol_FrameBgHovered] = Alpha(white, 0.12f);
  c[ImGuiCol_FrameBgActive] = Alpha(kAccent, 0.30f);
  c[ImGuiCol_TitleBg] = ImVec4(0.050f, 0.057f, 0.060f, 1.0f);
  c[ImGuiCol_TitleBgActive] = ImVec4(0.090f, 0.150f, 0.075f, 1.0f);
  c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.050f, 0.057f, 0.060f, 0.80f);
  c[ImGuiCol_ScrollbarBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
  c[ImGuiCol_ScrollbarGrab] = Alpha(white, 0.22f);
  c[ImGuiCol_ScrollbarGrabHovered] = Alpha(white, 0.34f);
  c[ImGuiCol_ScrollbarGrabActive] = kAccent;
  c[ImGuiCol_CheckMark] = kAccent;
  c[ImGuiCol_SliderGrab] = kAccent;
  c[ImGuiCol_SliderGrabActive] = Brighter(kAccent, 0.18f);
  c[ImGuiCol_Button] = Alpha(white, 0.08f);
  c[ImGuiCol_ButtonHovered] = Alpha(kAccent, 0.38f);
  c[ImGuiCol_ButtonActive] = Alpha(kAccent, 0.62f);
  c[ImGuiCol_Header] = Alpha(kAccent, 0.20f);
  c[ImGuiCol_HeaderHovered] = Alpha(kAccent, 0.38f);
  c[ImGuiCol_HeaderActive] = Alpha(kAccent, 0.55f);
  c[ImGuiCol_Separator] = Alpha(white, 0.10f);
  c[ImGuiCol_SeparatorHovered] = Alpha(kAccent, 0.60f);
  c[ImGuiCol_SeparatorActive] = kAccent;
  c[ImGuiCol_ResizeGrip] = Alpha(white, 0.10f);
  c[ImGuiCol_ResizeGripHovered] = Alpha(kAccent, 0.50f);
  c[ImGuiCol_ResizeGripActive] = kAccent;
  c[ImGuiCol_TextSelectedBg] = Alpha(kAccent, 0.35f);
  c[ImGuiCol_NavCursor] = Brighter(kAccent, 0.12f);  // the controller's focus: unmistakable
  c[ImGuiCol_NavWindowingHighlight] = Alpha(white, 0.70f);
  c[ImGuiCol_NavWindowingDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.35f);
  c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.55f);

  style.WindowBorderSize = 1.0f;
  style.FrameBorderSize = 0.0f;
  style.PopupBorderSize = 1.0f;
  style.WindowRounding = 10.0f;
  style.ChildRounding = 8.0f;
  style.PopupRounding = 8.0f;
  style.FrameRounding = 7.0f;
  style.GrabRounding = 7.0f;
  style.ScrollbarRounding = 9.0f;
  style.TabRounding = 7.0f;
  style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
  style.SeparatorTextBorderSize = 1.0f;
  if (touch) {
    // Rows a finger can hit: taller controls with space between them, a slider grab and a scroll bar wide
    // enough to drag, and a margin around every control that still counts as a hit.
    style.FramePadding = ImVec2(10.0f, 10.0f);
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.WindowPadding = ImVec2(14.0f, 12.0f);
    style.GrabMinSize = 26.0f;
    style.ScrollbarSize = 18.0f;
    style.TouchExtraPadding = ImVec2(3.0f, 3.0f);
  } else {
    style.FramePadding = ImVec2(10.0f, 6.0f);
    style.ItemSpacing = ImVec2(10.0f, 7.0f);
    style.WindowPadding = ImVec2(14.0f, 12.0f);
    style.GrabMinSize = 14.0f;
    style.ScrollbarSize = 14.0f;
  }
  style.ScaleAllSizes(scale);
}

bool ToggleRow(const char* label, bool* value) {
  const ImGuiStyle& style = ImGui::GetStyle();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const float height = ImGui::GetFrameHeight();
  const float width = std::max(ImGui::GetContentRegionAvail().x, height * 3.0f);
  const ImVec2 at = ImGui::GetCursorScreenPos();

  ImGui::PushID(label);
  // EnableNav: an InvisibleButton is skipped by the D-pad and the keyboard unless it asks for them.
  const bool pressed = ImGui::InvisibleButton("##toggle", ImVec2(width, height), ImGuiButtonFlags_EnableNav);
  ImGui::PopID();
  if (pressed) *value = !*value;
  const bool hovered = ImGui::IsItemHovered();
  const bool focused = ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;

  const ImVec2 end(at.x + width, at.y + height);
  if (hovered) draw->AddRectFilled(at, end, IM_COL32(255, 255, 255, 16), style.FrameRounding);
  if (focused) draw->AddRect(at, end, ImGui::GetColorU32(ImGuiCol_NavCursor), style.FrameRounding, 0, 2.0f);

  draw->AddText(ImVec2(at.x + style.FramePadding.x, at.y + (height - ImGui::GetTextLineHeight()) * 0.5f),
                ImGui::GetColorU32(ImGuiCol_Text), label);

  // The switch: a pill with a knob at the end that is the value.
  const float track_h = height * 0.62f, track_w = track_h * 1.85f;
  const ImVec2 track_min(end.x - track_w - style.FramePadding.x, at.y + (height - track_h) * 0.5f);
  const ImVec2 track_max(track_min.x + track_w, track_min.y + track_h);
  const ImU32 track = *value ? ImGui::GetColorU32(hovered ? Brighter(kAccent, 0.08f) : kAccent)
                             : IM_COL32(255, 255, 255, hovered ? 70 : 48);
  draw->AddRectFilled(track_min, track_max, track, track_h * 0.5f);
  const float knob_r = track_h * 0.5f - track_h * 0.14f;
  const float knob_x = *value ? track_max.x - track_h * 0.5f : track_min.x + track_h * 0.5f;
  draw->AddCircleFilled(ImVec2(knob_x, track_min.y + track_h * 0.5f), knob_r, IM_COL32(255, 255, 255, 255), 24);
  return pressed;
}

bool PageTab(const char* label, bool active) {
  const ImGuiStyle& style = ImGui::GetStyle();
  ImGui::PushStyleColor(ImGuiCol_Button, active ? Alpha(kAccent, 0.55f) : Alpha(ImVec4(1, 1, 1, 1), 0.07f));
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? Alpha(kAccent, 0.70f) : Alpha(kAccent, 0.30f));
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, Alpha(kAccent, 0.80f));
  const float width = ImGui::CalcTextSize(label).x + style.FramePadding.x * 4.0f;
  const bool pressed = ImGui::Button(label, ImVec2(width, 0.0f));
  ImGui::PopStyleColor(3);
  return pressed;
}

}  // namespace gtav::native::menu_style
