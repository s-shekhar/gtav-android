// gtav - trainer state and lists (see trainer.h).
#include "trainer.h"

#include <array>
#include <atomic>
#include <deque>
#include <mutex>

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

constexpr const char* kToggleNames[] = {"God mode", "Invincible vehicle", "Never wanted", "Infinite ammo"};

}  // namespace

bool Get(Toggle toggle) { return g_toggles[size_t(toggle)].load(std::memory_order_relaxed); }
void Set(Toggle toggle, bool on) { g_toggles[size_t(toggle)].store(on, std::memory_order_relaxed); }
const char* Name(Toggle toggle) { return kToggleNames[size_t(toggle)]; }

std::span<const Place> Places() { return kPlaces; }
std::span<const VehicleEntry> Vehicles() { return kVehicles; }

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
