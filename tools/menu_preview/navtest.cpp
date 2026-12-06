// Presses Down on: Switch 1, Button 1, Switch 2, Button 2, and prints what takes the focus, in order.
#include <imgui.h>
#include <cstdio>
#include <string>
#include <vector>
#include "menu_style.h"
namespace ms = gtav::native::menu_style;
int main() {
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  unsigned char* px; int w, h;
  io.Fonts->GetTexDataAsRGBA32(&px, &w, &h);
  io.DisplaySize = ImVec2(800, 600);
  io.DeltaTime = 1.0f / 60.0f;
  bool a = false, b = false;
  std::vector<std::string> order;
  std::string last;
  for (int frame = 0; frame < 60; ++frame) {
    // a Down press every 6th frame, held for 3
    io.AddKeyEvent(ImGuiKey_DownArrow, frame == 6);
    io.AddKeyEvent(ImGuiKey_UpArrow, frame == 12);   // one Down: onto the first item
    io.AddKeyEvent(ImGuiKey_Enter, frame >= 20 && frame < 23);     // then A / Enter
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(10, 10));
    ImGui::SetNextWindowSize(ImVec2(400, 300));
    ImGui::Begin("t");
    std::string focused;
    ms::ToggleRow("Switch 1", &a); if (ImGui::IsItemFocused()) focused = "Switch 1";
    ImGui::Button("Button 1");     if (ImGui::IsItemFocused()) focused = "Button 1";
    ms::ToggleRow("Switch 2", &b); if (ImGui::IsItemFocused()) focused = "Switch 2";
    ImGui::Button("Button 2");     if (ImGui::IsItemFocused()) focused = "Button 2";
    ImGui::End();
    ImGui::Render();
    if (!focused.empty() && focused != last) { order.push_back(focused); last = focused; }
  }
  std::printf("after Down, Up, Enter: Switch 1 is %s;  ", a ? "ON (toggled)" : "off");
  std::printf("focus order:");
  for (auto& s : order) std::printf("  %s", s.c_str());
  std::printf("\n");
}
