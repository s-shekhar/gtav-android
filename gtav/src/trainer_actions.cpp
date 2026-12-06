// gtav - the trainer's script side (see trainer.h): runs on the game's script thread, with the game's
// own script commands. Commands the debug code in pc_controls.cpp already uses are called by their
// handler address; the rest by name (NativeByName: 0 when this build of the game does not have it, and
// then the action does nothing and says so in the log).
#include <rex/logging.h>

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <iterator>
#include <set>
#include <string>
#include <string_view>

#include "native/menu.h"
#include "script_call.h"
#include "trainer.h"
#include "trainer_queue.h"

namespace gtav::trainer {
namespace {

using namespace gtav::script;
using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

// Script command handlers (the same ones pc_controls.cpp names).
constexpr uint32_t kSetEntityHealth = 0x82C9C078;      // SET_ENTITY_HEALTH(entity, health)
constexpr uint32_t kGetEntityCoords = 0x82C9ADD8;      // GET_ENTITY_COORDS(entity, alive) -> vector3
constexpr uint32_t kGetEntityHeading = 0x82C9AF18;     // GET_ENTITY_HEADING(entity) -> float
constexpr uint32_t kSetCoordsNoOffset = 0x82C9C000;    // SET_ENTITY_COORDS_NO_OFFSET(entity, x, y, z, 0, 0, 0)
constexpr uint32_t kSetEntityInvincible = 0x82C9C088;  // SET_ENTITY_INVINCIBLE(entity, on)
constexpr uint32_t kGetVehiclePedIsIn = 0x82D0C510;    // GET_VEHICLE_PED_IS_IN(ped, last)
constexpr uint32_t kSetPedIntoVehicle = 0x82D0C3D8;    // SET_PED_INTO_VEHICLE(ped, vehicle, seat)
constexpr uint32_t kGetClosestVehicle = 0x82D5F218;    // GET_CLOSEST_VEHICLE(x, y, z, radius, model, flags)
constexpr uint32_t kGiveWeapon = 0x82D5C0C8;           // GIVE_WEAPON_TO_PED(ped, hash, ammo, hidden, equip_now)
constexpr uint32_t kPlayerId = 0x82CE9A20;             // PLAYER_ID()
constexpr uint32_t kRequestModel = 0x82CF0CC0;         // REQUEST_MODEL(hash)
constexpr uint32_t kHasModelLoaded = 0x82CF0A90;       // HAS_MODEL_LOADED(hash)
constexpr uint32_t kModelNoLongerNeeded = 0x82CF0AE0;  // SET_MODEL_AS_NO_LONGER_NEEDED(hash)
constexpr uint32_t kCreateVehicle = 0x82D5CBC8;        // CREATE_VEHICLE(model, x, y, z, heading, 1, 1)
constexpr uint32_t kVehicleOnGround = 0x82D4E168;      // SET_VEHICLE_ON_GROUND_PROPERLY(vehicle)
constexpr uint32_t kGetEntityModel = 0x82CB2690;       // GET_ENTITY_MODEL(entity)
constexpr uint32_t kSetPedCanRagdoll = 0x82D0F398;     // SET_PED_CAN_RAGDOLL(ped, on)
constexpr uint32_t kSetClockTime = 0x82C77D10;         // SET_CLOCK_TIME(hour, minute, second)
constexpr uint32_t kPauseClock = 0x82C77D60;           // PAUSE_CLOCK(on)
constexpr uint32_t kSetWeatherPersist = 0x82C871C0;    // SET_WEATHER_TYPE_NOW_PERSIST(name)

// The three playable characters' models, the prefix of their stats (SP0 Michael, SP1 Franklin, SP2 Trevor)
// and the stat that holds each one's cash (the hash of its name).
struct Character {
  uint32_t model;
  const char* name;
  const char* stat_prefix;
  uint32_t cash_stat;
};
constexpr Character kCharacters[] = {
    {Joaat("player_zero"), "Michael", "SP0_", Joaat("SP0_TOTAL_CASH")},
    {Joaat("player_one"), "Franklin", "SP1_", Joaat("SP1_TOTAL_CASH")},
    {Joaat("player_two"), "Trevor", "SP2_", Joaat("SP2_TOTAL_CASH")},
};

// The skills "Max skills" sets to 100 % (stat names after the character's prefix).
constexpr const char* kSkillStats[] = {"STAMINA",          "STRENGTH",        "LUNG_CAPACITY", "SHOOTING_ABILITY",
                                       "WHEELIE_ABILITY",  "FLYING_ABILITY",  "STEALTH_ABILITY", "DRIVING_ABILITY"};
constexpr int64_t kMaxCash = 2147483647;  // a signed 32-bit stat

constexpr uint32_t kMaxHealth = 200;
constexpr uint32_t kMaxArmor = 100;
constexpr uint32_t kBlipWaypoint = 8;  // the map's waypoint blip sprite
constexpr uint32_t kAmmoGiven = 9999;

constexpr uint32_t kWeaponKit[] = {
    Joaat("WEAPON_PISTOL"),        Joaat("WEAPON_COMBATPISTOL"), Joaat("WEAPON_MICROSMG"),
    Joaat("WEAPON_SMG"),           Joaat("WEAPON_ASSAULTRIFLE"), Joaat("WEAPON_CARBINERIFLE"),
    Joaat("WEAPON_ADVANCEDRIFLE"), Joaat("WEAPON_PUMPSHOTGUN"),  Joaat("WEAPON_SNIPERRIFLE"),
    Joaat("WEAPON_HEAVYSNIPER"),   Joaat("WEAPON_RPG"),          Joaat("WEAPON_GRENADELAUNCHER"),
    Joaat("WEAPON_GRENADE"),       Joaat("WEAPON_STICKYBOMB"),   Joaat("WEAPON_MINIGUN"),
};

constexpr uint32_t F(float value) { return std::bit_cast<uint32_t>(value); }
float ToFloat(uint32_t bits) { return std::bit_cast<float>(bits); }

void Say(const std::string& text) {
  REXLOG_INFO("[trainer] {}", text);
  gtav::native::menu::SetNotice(text, 3.0);
}

// What one Tick works with.
struct Env {
  PPCContext& ctx;
  uint8_t* base;
  uint32_t ped;
  Clock::time_point now;

  uint32_t Call(uint32_t handler, std::initializer_list<uint32_t> args) const {
    return script::Call(ctx, base, At(base, handler), args);
  }
  // A script command by name; false (once logged) when this game does not have it.
  bool Native(std::string_view name, std::initializer_list<uint32_t> args, uint32_t* result = nullptr) const {
    const uint32_t handler = NativeByName(base, name);
    if (!handler) {
      static std::set<std::string> missing;
      if (missing.emplace(name).second) REXLOG_WARN("[trainer] this game has no script command '{}'", name);
      return false;
    }
    const uint32_t value = Call(handler, args);
    if (result) *result = value;
    return true;
  }
  uint32_t Player() const { return Call(kPlayerId, {}); }
  uint32_t Vehicle() const { return Call(kGetVehiclePedIsIn, {ped, 0}); }
  void Position(uint32_t entity, float out[3]) const {
    uint32_t xyz[3];
    CallVector(ctx, base, At(base, kGetEntityCoords), {entity, 1}, xyz);
    for (int i = 0; i < 3; ++i) out[i] = ToFloat(xyz[i]);
  }
};

// Work that takes several checks: waiting for the ground to load, for a model, for a freeze to end.
struct Pending {
  uint32_t frozen = 0;  // an entity held still while the world streams in around it
  Clock::time_point unfreeze_at{};

  bool waypoint = false;  // looking for the ground under the map's waypoint
  float waypoint_xy[2] = {};
  Clock::time_point waypoint_next{}, waypoint_give_up{};

  uint32_t model = 0;  // a vehicle waiting for its model
  std::string model_name;
  Clock::time_point model_give_up{};
} g;

void Unfreeze(const Env& e) {
  if (!g.frozen) return;
  e.Native("freeze_entity_position", {g.frozen, 0});
  g.frozen = 0;
}

void Freeze(const Env& e, uint32_t entity, milliseconds how_long) {
  Unfreeze(e);
  if (!e.Native("freeze_entity_position", {entity, 1})) return;
  g.frozen = entity;
  g.unfreeze_at = e.now + how_long;
}

// The player, or the vehicle they are in, to x y z. Held still for a moment: the world is not there yet.
void TeleportTo(const Env& e, float x, float y, float z, milliseconds freeze_for) {
  const uint32_t vehicle = e.Vehicle();
  const uint32_t entity = vehicle ? vehicle : e.ped;
  e.Native("load_scene", {F(x), F(y), F(z)});
  e.Call(kSetCoordsNoOffset, {entity, F(x), F(y), F(z), 0, 0, 0});
  if (freeze_for.count() > 0) Freeze(e, entity, freeze_for);
}

void StartWaypoint(const Env& e) {
  uint32_t blip = 0;
  const uint32_t coord_handler = NativeByName(e.base, "get_blip_info_id_coord");
  if (!e.Native("get_first_blip_info_id", {kBlipWaypoint}, &blip) || !blip || !coord_handler) {
    Say("Set a waypoint on the map first");
    return;
  }
  uint32_t xyz[3];
  CallVector(e.ctx, e.base, At(e.base, coord_handler), {blip}, xyz);
  g.waypoint_xy[0] = ToFloat(xyz[0]);
  g.waypoint_xy[1] = ToFloat(xyz[1]);
  g.waypoint = true;
  g.waypoint_next = e.now;
  g.waypoint_give_up = e.now + std::chrono::seconds(8);
  TeleportTo(e, g.waypoint_xy[0], g.waypoint_xy[1], 800.0f, std::chrono::seconds(10));  // high above, held while the ground loads
  Say("Teleporting to the waypoint...");
}

void StepWaypoint(const Env& e) {
  if (!g.waypoint || e.now < g.waypoint_next) return;
  g.waypoint_next = e.now + milliseconds(100);
  const uint32_t out = ScratchWord(e.ctx);
  Store32(e.base, out, 0);
  uint32_t found = 0;
  if (e.Native("get_ground_z_for_3d_coord", {F(g.waypoint_xy[0]), F(g.waypoint_xy[1]), F(1000.0f), out, 0}, &found) &&
      (found & 0xFF)) {
    g.waypoint = false;
    TeleportTo(e, g.waypoint_xy[0], g.waypoint_xy[1], ToFloat(Load32(e.base, out)) + 1.5f, milliseconds(1500));
    Say("Teleported to the waypoint");
  } else if (e.now >= g.waypoint_give_up) {
    g.waypoint = false;
    TeleportTo(e, g.waypoint_xy[0], g.waypoint_xy[1], 150.0f, milliseconds(0));
    Unfreeze(e);
    Say("The ground did not load: dropped from 150 m (use God mode)");
  }
}

void StartVehicle(const Env& e, int index) {
  const auto list = Vehicles();
  if (index < 0 || size_t(index) >= list.size()) return;
  g.model = Joaat(list[size_t(index)].model);
  g.model_name = list[size_t(index)].name;
  g.model_give_up = e.now + std::chrono::seconds(10);
}

void StepVehicle(const Env& e) {
  if (!g.model) return;
  e.Call(kRequestModel, {g.model});  // asked again every check, as the debug commands do
  if (e.Call(kHasModelLoaded, {g.model}) & 0xFF) {
    float at[3];
    e.Position(e.ped, at);
    const float heading = ToFloat(e.Call(kGetEntityHeading, {e.ped}));
    const float radians = heading * 3.14159265f / 180.0f;
    const uint32_t vehicle = e.Call(kCreateVehicle, {g.model, F(at[0] - 6.0f * std::sin(radians)),
                                                     F(at[1] + 6.0f * std::cos(radians)), F(at[2] + 1.0f), F(heading), 1, 1});
    if (vehicle) {
      e.Call(kVehicleOnGround, {vehicle});
      e.Call(kSetPedIntoVehicle, {e.ped, vehicle, uint32_t(-1)});
      Say(g.model_name + " spawned");
    } else {
      Say("The game would not create " + g.model_name);
    }
    e.Call(kModelNoLongerNeeded, {g.model});
    g.model = 0;
  } else if (e.now >= g.model_give_up) {
    Say(g.model_name + " did not load");
    g.model = 0;
  }
}

void EnterNearestVehicle(const Env& e) {
  float at[3];
  e.Position(e.ped, at);
  uint32_t vehicle = 0;
  for (uint32_t flags : {70u, 71u, 127u, 0u}) {
    vehicle = e.Call(kGetClosestVehicle, {F(at[0]), F(at[1]), F(at[2]), F(30.0f), 0, flags});
    if (vehicle) break;
  }
  if (vehicle) e.Call(kSetPedIntoVehicle, {e.ped, vehicle, uint32_t(-1)});
  Say(vehicle ? "In the nearest vehicle" : "No vehicle within 30 m");
}

void RepairVehicle(const Env& e) {
  const uint32_t vehicle = e.Vehicle();
  if (!vehicle) return Say("Not in a vehicle");
  e.Native("set_vehicle_fixed", {vehicle});
  e.Native("set_vehicle_deformation_fixed", {vehicle});
  Say("Vehicle repaired");
}

// "$1,234,567"
std::string Dollars(int64_t amount) {
  std::string digits = std::to_string(amount), out;
  for (size_t i = 0; i < digits.size(); ++i) {
    if (i && (digits.size() - i) % 3 == 0) out += ',';
    out += digits[i];
  }
  return "$" + out;
}

// The character being played; null (after saying so) when it is none of the three.
const Character* CurrentCharacter(const Env& e) {
  const uint32_t model = e.Call(kGetEntityModel, {e.ped});
  for (const Character& c : kCharacters)
    if (c.model == model) return &c;
  Say("This works while playing Michael, Franklin or Trevor");
  return nullptr;
}

// Adds to the cash stat of the character being played (read, add, write back).
void AddMoney(const Env& e, int dollars) {
  const Character* who = CurrentCharacter(e);
  if (!who) return;
  const uint32_t out = ScratchWord(e.ctx);
  Store32(e.base, out, 0);
  uint32_t read = 0;
  if (!e.Native("stat_get_int", {who->cash_stat, out, 0}, &read) || !(read & 0xFF))
    return Say(std::string("Could not read ") + who->name + "'s cash");
  const int64_t total = std::clamp<int64_t>(int64_t(int32_t(Load32(e.base, out))) + dollars, 0, kMaxCash);
  if (!e.Native("stat_set_int", {who->cash_stat, uint32_t(total), 1})) return Say("Could not change the cash");
  Say(std::string(who->name) + " now has " + Dollars(total));
}

// Every skill stat of the character being played to 100 %. Says how many of them the game accepted.
void MaxSkills(const Env& e) {
  const Character* who = CurrentCharacter(e);
  if (!who) return;
  int accepted = 0;
  for (const char* skill : kSkillStats) {
    uint32_t result = 0;
    if (e.Native("stat_set_int", {Joaat(std::string(who->stat_prefix) + skill), 100, 1}, &result) && (result & 0xFF)) ++accepted;
  }
  Say(std::string(who->name) + ": " + std::to_string(accepted) + " of " + std::to_string(std::size(kSkillStats)) +
      " skills at 100%");
}

void CleanVehicle(const Env& e) {
  const uint32_t vehicle = e.Vehicle();
  if (!vehicle) return Say("Not in a vehicle");
  e.Native("set_vehicle_dirt_level", {vehicle, F(0.0f)});
  Say("Vehicle washed");
}

// A kick forward: 12 m/s (about 43 km/h) more than the vehicle has, to at most 80 m/s.
void BoostVehicle(const Env& e) {
  const uint32_t vehicle = e.Vehicle();
  if (!vehicle) return Say("Not in a vehicle");
  uint32_t speed_bits = 0;
  e.Native("get_entity_speed", {vehicle}, &speed_bits);
  e.Native("set_vehicle_forward_speed", {vehicle, F(std::min(ToFloat(speed_bits) + 12.0f, 80.0f))});
}

void PaintVehicle(const Env& e, int index) {
  const auto paints = Paints();
  if (index < 0 || size_t(index) >= paints.size()) return;
  const uint32_t vehicle = e.Vehicle();
  if (!vehicle) return Say("Not in a vehicle");
  const uint32_t color = uint32_t(paints[size_t(index)].color);
  e.Native("set_vehicle_colours", {vehicle, color, color});
  Say(std::string("Painted ") + paints[size_t(index)].name);
}

void SetTime(const Env& e, int index) {
  const auto times = TimesOfDay();
  if (index < 0 || size_t(index) >= times.size()) return;
  e.Call(kSetClockTime, {uint32_t(times[size_t(index)].hour), 0, 0});
  Say(std::string("Time: ") + times[size_t(index)].label);
}

void SetWeather(const Env& e, int index) {
  const auto weathers = Weathers();
  if (index < 0 || size_t(index) >= weathers.size()) return;
  e.Call(kSetWeatherPersist, {ScratchString(e.ctx, e.base, weathers[size_t(index)].type)});
  Say(std::string("Weather: ") + weathers[size_t(index)].label);
}

void SaveSpot(const Env& e, int index) {
  float at[3];
  e.Position(e.ped, at);
  SetSpot(index, {true, at[0], at[1], at[2]});
  Say("Saved spot " + std::to_string(index + 1));
}

void GoToSpot(const Env& e, int index) {
  const Spot spot = GetSpot(index);
  if (!spot.saved) return Say("Spot " + std::to_string(index + 1) + " is empty");
  TeleportTo(e, spot.x, spot.y, spot.z + 1.0f, milliseconds(2500));
  Say("Teleported to spot " + std::to_string(index + 1));
}

void Run(const Env& e, const Request& request) {
  switch (request.op) {
    case Op::kHeal:
      e.Call(kSetEntityHealth, {e.ped, kMaxHealth});
      return Say("Health restored");
    case Op::kArmor:
      e.Native("set_ped_armour", {e.ped, kMaxArmor});
      return Say("Armor restored");
    case Op::kSetWanted: {
      const uint32_t player = e.Player();
      e.Native("set_player_wanted_level", {player, uint32_t(request.arg), 0});
      e.Native("set_player_wanted_level_now", {player, 0});
      return Say(request.arg ? "Wanted level " + std::to_string(request.arg) : "Wanted level cleared");
    }
    case Op::kAddMoney: return AddMoney(e, request.arg);
    case Op::kMaxSkills: return MaxSkills(e);
    case Op::kSaveSpot: return SaveSpot(e, request.arg);
    case Op::kTeleportSpot: return GoToSpot(e, request.arg);
    case Op::kCleanVehicle: return CleanVehicle(e);
    case Op::kBoostVehicle: return BoostVehicle(e);
    case Op::kPaintVehicle: return PaintVehicle(e, request.arg);
    case Op::kSetTime: return SetTime(e, request.arg);
    case Op::kSetWeather: return SetWeather(e, request.arg);
    case Op::kAutoWeather:
      e.Native("clear_weather_type_persist", {});
      return Say("Weather: automatic");
    case Op::kTeleportPlace: {
      const auto places = Places();
      if (request.arg < 0 || size_t(request.arg) >= places.size()) return;
      const Place& place = places[size_t(request.arg)];
      TeleportTo(e, place.x, place.y, place.z, std::chrono::milliseconds(2500));
      return Say(std::string("Teleported to ") + place.name);
    }
    case Op::kTeleportWaypoint: return StartWaypoint(e);
    case Op::kRepairVehicle: return RepairVehicle(e);
    case Op::kEnterNearestVehicle: return EnterNearestVehicle(e);
    case Op::kSpawnVehicle: return StartVehicle(e, request.arg);
    case Op::kGiveWeapons:
      for (uint32_t weapon : kWeaponKit) e.Call(kGiveWeapon, {e.ped, weapon, kAmmoGiven, 0, 0});
      return Say("Weapons and ammo given");
  }
}

// The toggles, applied twice a second while on and once more when switched off.
struct Applied {
  bool god = false, ammo = false, ragdoll = false, clock = false;
  uint32_t god_vehicle = 0, tire_vehicle = 0;  // the vehicles each per-vehicle switch was applied to, to undo it
  Clock::time_point next{};
} applied;

// A per-vehicle setting: applied to the vehicle the player is in while `on`, undone on the vehicle it was applied
// to when switched off or when the player moves to another.
template <class Apply>
void KeepOnVehicle(bool on, uint32_t vehicle, uint32_t& applied_to, Apply apply) {
  if (applied_to && (!on || applied_to != vehicle)) {
    apply(applied_to, false);
    applied_to = 0;
  }
  if (on && vehicle) {
    apply(vehicle, true);
    applied_to = vehicle;
  }
}

void ApplyToggles(const Env& e) {
  if (e.now < applied.next) return;
  applied.next = e.now + milliseconds(500);

  const bool god = Get(Toggle::kGodMode);
  if (god || applied.god) e.Call(kSetEntityInvincible, {e.ped, god});
  applied.god = god;

  const bool no_ragdoll = Get(Toggle::kNoRagdoll);
  if (no_ragdoll || applied.ragdoll) e.Call(kSetPedCanRagdoll, {e.ped, !no_ragdoll});
  applied.ragdoll = no_ragdoll;

  const bool frozen_clock = Get(Toggle::kFreezeClock);
  if (frozen_clock || applied.clock) e.Call(kPauseClock, {frozen_clock});
  applied.clock = frozen_clock;

  const uint32_t vehicle = e.Vehicle();
  KeepOnVehicle(Get(Toggle::kVehicleGod), vehicle, applied.god_vehicle,
                [&](uint32_t v, bool on) { e.Call(kSetEntityInvincible, {v, on}); });
  KeepOnVehicle(Get(Toggle::kTireProof), vehicle, applied.tire_vehicle,
                [&](uint32_t v, bool on) { e.Native("set_vehicle_tyres_can_burst", {v, !on}); });

  if (Get(Toggle::kNeverWanted)) {
    const uint32_t player = e.Player();
    uint32_t level = 0;
    if (e.Native("get_player_wanted_level", {player}, &level) && level) {
      e.Native("set_player_wanted_level", {player, 0, 0});
      e.Native("set_player_wanted_level_now", {player, 0});
    }
  }

  const bool ammo = Get(Toggle::kInfiniteAmmo);
  if (ammo || applied.ammo) e.Native("set_ped_infinite_ammo_clip", {e.ped, ammo});
  applied.ammo = ammo;
}

}  // namespace

void Tick(PPCContext& ctx, uint8_t* base, uint32_t ped) {
  const Env env{ctx, base, ped, Clock::now()};
  for (Request request; Take(request);) Run(env, request);
  ApplyToggles(env);
  StepWaypoint(env);
  StepVehicle(env);
  if (g.frozen && env.now >= g.unfreeze_at) Unfreeze(env);
}

}  // namespace gtav::trainer
