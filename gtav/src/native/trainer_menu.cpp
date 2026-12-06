#include "trainer_menu.h"

#include <imgui.h>

#include <cfloat>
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

// The player: health, weapons, money.
void DrawPlayer() {
  if (ImGui::CollapsingHeader("Player", ImGuiTreeNodeFlags_DefaultOpen)) {
    Toggle(tr::Toggle::kGodMode);
    Toggle(tr::Toggle::kInfiniteAmmo);
    Button("Restore health", tr::Op::kHeal);
    Button("Restore armor", tr::Op::kArmor);
    Button("Give weapons and ammo", tr::Op::kGiveWeapons);
  }

  if (ImGui::CollapsingHeader("Money")) {
    ImGui::TextDisabled("Added to the character you are playing.");
    Button("+ $10,000", tr::Op::kAddMoney, 10'000);
    Button("+ $100,000", tr::Op::kAddMoney, 100'000);
    Button("+ $1,000,000", tr::Op::kAddMoney, 1'000'000);
  }
}

// The police, where the player is, and what they drive.
void DrawWorld() {
  if (ImGui::CollapsingHeader("Wanted level")) {
    Toggle(tr::Toggle::kNeverWanted);
    for (int level = 0; level <= 5; ++level) {
      if (level) ImGui::SameLine();
      const std::string label = level ? std::to_string(level) + "##wanted" : "Clear##wanted";
      if (ImGui::Button(label.c_str())) tr::Post(tr::Op::kSetWanted, level);
    }
  }

  if (ImGui::CollapsingHeader("Teleport")) {
    Button("To the map waypoint", tr::Op::kTeleportWaypoint);
    int index = 0;
    for (const tr::Place& place : tr::Places()) Button(place.name, tr::Op::kTeleportPlace, index++);
  }

  if (ImGui::CollapsingHeader("Vehicles")) {
    Toggle(tr::Toggle::kVehicleGod);
    Button("Get into the nearest vehicle", tr::Op::kEnterNearestVehicle);
    Button("Repair my vehicle", tr::Op::kRepairVehicle);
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
