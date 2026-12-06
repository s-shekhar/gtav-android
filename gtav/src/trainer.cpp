// gtav - trainer state and lists (see trainer.h).
#include "trainer.h"

#include <array>
#include <atomic>
#include <deque>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <mutex>
#include <string>

#include "native/paths.h"
#include "trainer_queue.h"

namespace gtav::trainer {
namespace {

std::array<std::atomic<bool>, size_t(Toggle::kCount)> g_toggles{};

std::mutex g_mutex;
std::deque<Request> g_requests;
std::atomic<bool> g_has_requests{false};

// Coordinates of well-known spots, a few metres above the ground (the game drops the player onto it).
constexpr Place kPlaces[] = {
    {"Los Santos Airport", -1336.0f, -3044.0f, 15.0f},
    {"Del Perro Pier", -1850.0f, -1231.0f, 15.0f},
    {"Maze Bank Tower roof", -75.0f, -819.0f, 328.0f},
    {"Vinewood sign", 711.0f, 1198.0f, 350.0f},
    {"Galileo Observatory", -439.0f, 1077.0f, 354.0f},
    {"Michael's house", -813.0f, 180.0f, 74.0f},
    {"Franklin's house (hills)", 8.0f, 549.0f, 177.0f},
    {"Trevor's trailer", 1973.0f, 3815.0f, 35.0f},
    {"Sandy Shores airfield", 1747.0f, 3273.0f, 43.0f},
    {"Paleto Bay", -379.0f, 6066.0f, 33.0f},
    {"Mount Chiliad summit", 502.0f, 5594.0f, 800.0f},
};

// Models of the original release (a model the game does not have never finishes loading: the spawn gives up).
constexpr VehicleEntry kVehicles[] = {
    {"Infernus (sports car)", "INFERNUS"}, {"Adder (super car)", "ADDER"},   {"Zentorno (super car)", "ZENTORNO"},
    {"Comet (sports car)", "COMET2"},      {"Blista (compact)", "BLISTA"},   {"Bati 801 (motorbike)", "BATI"},
    {"Sanchez (dirt bike)", "SANCHEZ"},    {"Rhino (tank)", "RHINO"},        {"Dump truck", "DUMP"},
    {"Buzzard (helicopter)", "BUZZARD"},   {"Maverick (helicopter)", "MAVERICK"}, {"Lazer (jet)", "LAZER"},
};

// The game's colour indices (a wrong one only paints a neighbouring shade).
constexpr Paint kPaints[] = {
    {"Black", 0, {0.05f, 0.05f, 0.06f}},   {"Silver", 4, {0.70f, 0.72f, 0.75f}}, {"White", 111, {0.96f, 0.96f, 0.96f}},
    {"Red", 27, {0.80f, 0.08f, 0.08f}},    {"Orange", 38, {0.95f, 0.50f, 0.10f}}, {"Yellow", 88, {0.97f, 0.82f, 0.10f}},
    {"Green", 53, {0.12f, 0.62f, 0.25f}},  {"Blue", 64, {0.12f, 0.30f, 0.80f}},   {"Purple", 145, {0.50f, 0.20f, 0.70f}},
    {"Pink", 135, {0.95f, 0.35f, 0.65f}},
};

// Weather type names the game's weather command takes.
constexpr WeatherEntry kWeathers[] = {
    {"Sunny", "EXTRASUNNY"}, {"Clear", "CLEAR"},   {"Clouds", "CLOUDS"}, {"Overcast", "OVERCAST"},
    {"Rain", "RAIN"},        {"Thunder", "THUNDER"}, {"Fog", "FOGGY"},   {"Smog", "SMOG"},
};

constexpr TimeOfDay kTimes[] = {
    {"Dawn  6:00", 6}, {"Morning  9:00", 9}, {"Noon  12:00", 12}, {"Evening  18:00", 18}, {"Night  22:00", 22}, {"Midnight  0:00", 0},
};

constexpr const char* kToggleNames[] = {"God mode",    "Invincible vehicle", "Never wanted",    "Infinite ammo",
                                        "No ragdoll",  "Bulletproof tires",  "Freeze the clock"};
static_assert(std::size(kToggleNames) == size_t(Toggle::kCount));

// Saved spots: one "x y z" line each, an empty slot is "-".
std::mutex g_spot_mutex;
std::array<Spot, kSpotCount> g_spots;
bool g_spots_loaded = false;

std::filesystem::path SpotFile() { return gtav::native::ExeDir() / "trainer_spots.txt"; }

void LoadSpotsLocked() {
  if (g_spots_loaded) return;
  g_spots_loaded = true;
  std::ifstream in(SpotFile());
  for (Spot& spot : g_spots) {
    std::string first;
    if (!(in >> first)) break;
    if (first == "-") continue;
    spot.x = std::strtof(first.c_str(), nullptr);
    spot.saved = bool(in >> spot.y >> spot.z);
  }
}

void SaveSpotsLocked() {
  std::ofstream out(SpotFile(), std::ios::trunc);
  for (const Spot& spot : g_spots) {
    if (spot.saved) out << spot.x << ' ' << spot.y << ' ' << spot.z << '\n';
    else out << "-\n";
  }
}

}  // namespace

bool Get(Toggle toggle) { return g_toggles[size_t(toggle)].load(std::memory_order_relaxed); }
void Set(Toggle toggle, bool on) { g_toggles[size_t(toggle)].store(on, std::memory_order_relaxed); }
const char* Name(Toggle toggle) { return kToggleNames[size_t(toggle)]; }

std::span<const Place> Places() { return kPlaces; }
std::span<const VehicleEntry> Vehicles() { return kVehicles; }
std::span<const Paint> Paints() { return kPaints; }
std::span<const WeatherEntry> Weathers() { return kWeathers; }
std::span<const TimeOfDay> TimesOfDay() { return kTimes; }

Spot GetSpot(int index) {
  if (index < 0 || index >= kSpotCount) return {};
  std::lock_guard lock(g_spot_mutex);
  LoadSpotsLocked();
  return g_spots[size_t(index)];
}

void SetSpot(int index, const Spot& spot) {
  if (index < 0 || index >= kSpotCount) return;
  std::lock_guard lock(g_spot_mutex);
  LoadSpotsLocked();
  g_spots[size_t(index)] = spot;
  SaveSpotsLocked();
}

void Post(Op op, int arg) {
  std::lock_guard lock(g_mutex);
  if (g_requests.size() < 16) g_requests.push_back({op, arg});  // a held button must not pile up
  g_has_requests.store(true, std::memory_order_release);
}

bool Take(Request& out) {
  if (!g_has_requests.load(std::memory_order_acquire)) return false;
  std::lock_guard lock(g_mutex);
  if (g_requests.empty()) return false;
  out = g_requests.front();
  g_requests.pop_front();
  if (g_requests.empty()) g_has_requests.store(false, std::memory_order_release);
  return true;
}

}  // namespace gtav::trainer
