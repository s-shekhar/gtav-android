#include "trainer_menu.h"

#include <imgui.h>

#include <cfloat>
#include <cstdio>
#include <string>

#include "../trainer.h"
#include "menu_style.h"

namespace gtav::native::trainer_menu {
namespace {

namespace tr = gtav::trainer;

const ImVec2 kFullWidth(-FLT_MIN, 0.0f);  // a button as wide as its column: the whole row is the target

void Toggle(tr::Toggle toggle) {
  bool on = tr::Get(toggle);
  if (menu_style::ToggleRow(tr::Name(toggle), &on)) tr::Set(toggle, on);
}

void Button(const char* label, tr::Op op, int arg = 0) {
  if (ImGui::Button(label, kFullWidth)) tr::Post(op, arg);
}

// A grid of equal buttons that fill the column, `columns` to a row; `label(i)` names button i, which posts
// (op, i). `id` keeps the buttons of different grids apart.
template <class Label>
void Grid(const char* id, int count, int columns, tr::Op op, Label label) {
  const float total = ImGui::GetContentRegionAvail().x;
  const float width = (total - ImGui::GetStyle().ItemSpacing.x * float(columns - 1)) / float(columns);
  for (int i = 0; i < count; ++i) {
    if (i % columns) ImGui::SameLine();
    const std::string text = std::string(label(i)) + "##" + id + std::to_string(i);
    if (ImGui::Button(text.c_str(), ImVec2(width, 0.0f))) tr::Post(op, i);
  }
}

// Two buttons side by side, each posting (op, arg).
void Pair(const char* left, tr::Op left_op, const char* right, tr::Op right_op, int arg) {
  const float width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
  const std::string a = std::string(left) + "##l" + std::to_string(arg), b = std::string(right) + "##r" + std::to_string(arg);
  if (ImGui::Button(a.c_str(), ImVec2(width, 0.0f))) tr::Post(left_op, arg);
  ImGui::SameLine();
  if (ImGui::Button(b.c_str(), ImVec2(width, 0.0f))) tr::Post(right_op, arg);
}

// Colour swatches that wrap to the column's width.
void PaintSwatches() {
  const auto paints = tr::Paints();
  const float size = ImGui::GetFrameHeight() * 1.15f;
  const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
  for (size_t i = 0; i < paints.size(); ++i) {
    const tr::Paint& paint = paints[i];
    const ImVec4 color(paint.rgb[0], paint.rgb[1], paint.rgb[2], 1.0f);
    if (ImGui::ColorButton((std::string("##paint") + paint.name).c_str(), color,
                           ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoAlpha, ImVec2(size, size)))
      tr::Post(tr::Op::kPaintVehicle, int(i));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", paint.name);
    const float last = ImGui::GetItemRectMax().x;
    if (i + 1 < paints.size() && last + ImGui::GetStyle().ItemSpacing.x + size < right) ImGui::SameLine();
  }
}

// The player: health, weapons, skills, police, money, then the sky.
void DrawPlayer() {
  if (ImGui::CollapsingHeader("Player", ImGuiTreeNodeFlags_DefaultOpen)) {
    Toggle(tr::Toggle::kGodMode);
    Toggle(tr::Toggle::kInfiniteAmmo);
    Toggle(tr::Toggle::kNoRagdoll);
    Button("Restore health", tr::Op::kHeal);
    Button("Restore armor", tr::Op::kArmor);
    Button("Give weapons and ammo", tr::Op::kGiveWeapons);
    Button("Max all skills", tr::Op::kMaxSkills);
  }

  if (ImGui::CollapsingHeader("Wanted level")) {
    Toggle(tr::Toggle::kNeverWanted);
    static const char* const kLevels[] = {"Clear", "1", "2", "3", "4", "5"};  // the button's index is the level
    Grid("wanted", 6, 3, tr::Op::kSetWanted, [](int i) { return kLevels[i]; });
  }

  if (ImGui::CollapsingHeader("Money")) {
    ImGui::TextDisabled("Added to the character you are playing.");
    Button("+ $10,000", tr::Op::kAddMoney, 10'000);
    Button("+ $100,000", tr::Op::kAddMoney, 100'000);
    Button("+ $1,000,000", tr::Op::kAddMoney, 1'000'000);
  }

  if (ImGui::CollapsingHeader("Time and weather")) {
    Toggle(tr::Toggle::kFreezeClock);
    const auto times = tr::TimesOfDay();
    Grid("time", int(times.size()), 2, tr::Op::kSetTime, [&](int i) { return times[size_t(i)].label; });
    ImGui::Spacing();
    const auto weathers = tr::Weathers();
    Grid("weather", int(weathers.size()), 2, tr::Op::kSetWeather, [&](int i) { return weathers[size_t(i)].label; });
    Button("Automatic weather", tr::Op::kAutoWeather);
  }
}

// Where the player is, and what they drive.
void DrawWorld() {
  if (ImGui::CollapsingHeader("Teleport")) {
    Button("To the map waypoint", tr::Op::kTeleportWaypoint);
    ImGui::TextDisabled("Your spots (saved where you stand):");
    for (int i = 0; i < tr::kSpotCount; ++i) {
      const tr::Spot spot = tr::GetSpot(i);
      char save[32], go[64];
      std::snprintf(save, sizeof(save), "Save spot %d", i + 1);
      if (spot.saved) std::snprintf(go, sizeof(go), "Go: %.0f, %.0f", spot.x, spot.y);
      else std::snprintf(go, sizeof(go), "Go: empty");
      Pair(save, tr::Op::kSaveSpot, go, tr::Op::kTeleportSpot, i);
    }
    ImGui::TextDisabled("Places:");
    int index = 0;
    for (const tr::Place& place : tr::Places()) Button(place.name, tr::Op::kTeleportPlace, index++);
  }

  if (ImGui::CollapsingHeader("Vehicles")) {
    Toggle(tr::Toggle::kVehicleGod);
    Toggle(tr::Toggle::kTireProof);
    Button("Get into the nearest vehicle", tr::Op::kEnterNearestVehicle);
    Button("Boost forward", tr::Op::kBoostVehicle);
    Pair("Repair", tr::Op::kRepairVehicle, "Wash", tr::Op::kCleanVehicle, 0);
    ImGui::TextDisabled("Paint:");
    PaintSwatches();
    ImGui::TextDisabled("Spawn one ahead of you and get in:");
    int index = 0;
    for (const tr::VehicleEntry& vehicle : tr::Vehicles()) Button(vehicle.name, tr::Op::kSpawnVehicle, index++);
  }
}

}  // namespace

void DrawContents(float scale) {
  ImGui::TextDisabled("Single player only. Back up your save first.");
  // Wide windows (a phone, a desktop window dragged wide) get two columns; a narrow one stacks them.
  const bool two_columns = ImGui::GetContentRegionAvail().x > 640.0f * scale;
  if (two_columns) ImGui::Columns(2, "trainer", false);
  DrawPlayer();
  if (two_columns) ImGui::NextColumn();
  DrawWorld();
  if (two_columns) ImGui::Columns(1);
}

}  // namespace gtav::native::trainer_menu
