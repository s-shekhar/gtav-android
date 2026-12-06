// gtav - trainer: cheats for the single-player game, driven from the trainer page of the settings menu.
//
// Two sides that never touch each other's data: the menu (render thread) posts requests and flips
// toggles here; the game's script thread (the hook in pc_controls.cpp) calls Tick(), which carries
// them out with the game's own script commands. trainer.cpp holds the state and the lists,
// trainer_actions.cpp the script side, native/trainer_menu.cpp the page.
#pragma once

#include <cstdint>
#include <span>

struct PPCContext;

namespace gtav::trainer {

// Things the player can switch on; each is re-applied while on (a respawn or a character switch
// gives the game a new ped) and undone when switched off. Never saved: every launch starts off.
enum class Toggle : uint8_t {
  kGodMode,
  kVehicleGod,
  kNeverWanted,
  kInfiniteAmmo,
  kNoRagdoll,
  kTireProof,
  kFreezeClock,
  kCount
};
bool Get(Toggle toggle);
void Set(Toggle toggle, bool on);
const char* Name(Toggle toggle);

// One-shot requests; `arg` indexes the list the op names (Places(), Vehicles(), Paints(), Weathers(),
// TimesOfDay(), a saved spot), or is the wanted level, or the dollars to add.
enum class Op : uint8_t {
  kHeal,
  kArmor,
  kSetWanted,
  kAddMoney,
  kMaxSkills,
  kTeleportPlace,
  kTeleportWaypoint,
  kSaveSpot,
  kTeleportSpot,
  kRepairVehicle,
  kCleanVehicle,
  kBoostVehicle,
  kPaintVehicle,
  kEnterNearestVehicle,
  kSpawnVehicle,
  kGiveWeapons,
  kSetTime,
  kSetWeather,
  kAutoWeather,
};
void Post(Op op, int arg = 0);  // any thread

struct Place {
  const char* name;
  float x, y, z;  // a little above the ground
};
struct VehicleEntry {
  const char* name;
  const char* model;  // the game's model name (hashed with joaat)
};
struct Paint {
  const char* name;
  int color;      // the game's colour index
  float rgb[3];   // roughly what it looks like, for the swatch
};
struct WeatherEntry {
  const char* label;
  const char* type;  // the game's weather type name
};
struct TimeOfDay {
  const char* label;
  int hour;
};
std::span<const Place> Places();
std::span<const VehicleEntry> Vehicles();
std::span<const Paint> Paints();
std::span<const WeatherEntry> Weathers();
std::span<const TimeOfDay> TimesOfDay();

// Spots the player saves with "Save here" (kept in trainer_spots.txt next to the logs, across launches).
constexpr int kSpotCount = 5;
struct Spot {
  bool saved = false;
  float x = 0, y = 0, z = 0;
};
Spot GetSpot(int index);  // any thread
void SetSpot(int index, const Spot& spot);

// Script thread, from the hook in pc_controls.cpp (about every 30 ms): runs the posted requests
// and keeps the toggles applied. `ped` is the player ped.
void Tick(PPCContext& ctx, uint8_t* base, uint32_t ped);

}  // namespace gtav::trainer
