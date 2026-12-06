// gtav - calling the game's own script commands (natives) from our code.
//
// Shared by the keyboard/mouse layer (pc_controls.cpp) and the trainer (trainer_actions.cpp). A native is
// called as the script VM does, so call these only on the game's script thread (the hook in
// pc_controls.cpp), where the game's data is owned.
#pragma once

#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "native/safe_read.h"

namespace gtav::script {

constexpr uint32_t Joaat(std::string_view s) {
  uint32_t h = 0;
  for (char c : s) {
    h += uint8_t(c >= 'A' && c <= 'Z' ? c + 32 : c);
    h += h << 10;
    h ^= h >> 6;
  }
  h += h << 3;
  h ^= h >> 11;
  h += h << 15;
  return h;
}

inline uint32_t Load32(uint8_t* base, uint32_t a) {
  const uint8_t* p = base + a;
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
inline void Store32(uint8_t* base, uint32_t a, uint32_t v) {
  uint8_t* p = base + a;
  p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v);
}

// Calls a script command handler as the script VM does: r3 = {result*, argc, args*}, 4-byte
// arguments. Scratch space below the stack pointer, with the stack pointer moved past it.
using Handler = void (*)(PPCContext&, uint8_t*);
inline uint32_t Call(PPCContext& ctx, uint8_t* base, Handler fn, std::initializer_list<uint32_t> args) {
  const PPCContext saved = ctx;
  const uint32_t sp = (ctx.r1.u32 - 512) & ~15u;
  const uint32_t call = sp + 256, argv = sp + 288, result = sp + 352;
  Store32(base, call + 0, result);
  Store32(base, call + 4, uint32_t(args.size()));
  Store32(base, call + 8, argv);
  uint32_t i = 0;
  for (uint32_t a : args) Store32(base, argv + 4 * i++, a);
  Store32(base, result, 0);
  ctx.r1.u32 = sp;
  ctx.r3.u64 = call;
  fn(ctx, base);
  const uint32_t r = Load32(base, result);
  ctx = saved;
  return r;
}

// As Call, for commands that return a vector: its three floats (raw bits) into out.
inline void CallVector(PPCContext& ctx, uint8_t* base, Handler fn, std::initializer_list<uint32_t> args, uint32_t out[3]) {
  const PPCContext saved = ctx;
  const uint32_t sp = (ctx.r1.u32 - 512) & ~15u;
  const uint32_t call = sp + 256, argv = sp + 288, result = sp + 352;
  Store32(base, call + 0, result);
  Store32(base, call + 4, uint32_t(args.size()));
  Store32(base, call + 8, argv);
  uint32_t i = 0;
  for (uint32_t a : args) Store32(base, argv + 4 * i++, a);
  ctx.r1.u32 = sp;
  ctx.r3.u64 = call;
  fn(ctx, base);
  for (int k = 0; k < 3; ++k) out[k] = Load32(base, result + 4 * k);
  ctx = saved;
}

// A handler gtav_game doesn't export, by guest address: from the recompiled code's function
// table (after the image, 8 bytes per 4-byte instruction, as REX_LOOKUP_FUNC in gtav_pch.h).
inline Handler At(uint8_t* base, uint32_t address) {
  constexpr uint64_t kTable = 0x82000000ull + 0x1F50000ull, kCodeBase = 0x82210000ull;
  return *reinterpret_cast<Handler*>(base + kTable + (address - kCodeBase) * 2);
}
// A script command by name, from the native table: nodes of [next][7 handlers][count][7 hashes],
// old-gen hash = joaat of the lower-case name. 0 when not found. Searched once per name.
inline uint32_t NativeByName(uint8_t* base, std::string_view name) {
  static std::unordered_map<uint32_t, uint32_t> cache;
  const uint32_t want = Joaat(name);
  if (const auto it = cache.find(want); it != cache.end()) return it->second;
  uint32_t found = 0;
  std::vector<uint8_t> chunk(1u << 20);
  for (uint64_t a = 0x40000000; a < 0x100000000ull && !found; a += chunk.size()) {
    if (a >= 0x80000000ull && a < 0x82000000ull) continue;
    if (!gtav::native::SafeReadMemory(chunk.data(), base + a, chunk.size())) continue;
    for (size_t o = 0; o + 4 <= chunk.size() && !found; o += 4) {
      const uint32_t v = uint32_t(chunk[o]) << 24 | uint32_t(chunk[o + 1]) << 16 | uint32_t(chunk[o + 2]) << 8 | chunk[o + 3];
      if (v != want) continue;
      const uint32_t at = uint32_t(a + o);
      for (uint32_t i = 0; i < 7 && !found; i++) {
        const uint32_t node = at - 0x24 - 4 * i, count = Load32(base, node + 0x20);
        const uint32_t handler = Load32(base, node + 4 + 4 * i);
        if (i < count && count <= 7 && handler >= 0x82210000 && handler < 0x83F50000) found = handler;
      }
    }
  }
  cache[want] = found;
  return found;
}

// A script name for the next Call: written into the same scratch area, past Call's own use.
inline uint32_t ScratchString(PPCContext& ctx, uint8_t* base, const std::string& text) {
  const uint32_t sp = (ctx.r1.u32 - 512) & ~15u;
  const uint32_t at = sp + 400;
  const size_t n = std::min<size_t>(text.size(), 100);
  std::memcpy(base + at, text.data(), n);
  base[at + n] = 0;
  return at;
}

// A word of guest memory for a command's output argument (a pointer to a float, say), clear of what Call
// and ScratchString use: the top of the scratch area below the stack pointer.
inline uint32_t ScratchWord(PPCContext& ctx) { return ((ctx.r1.u32 - 512) & ~15u) + 504; }

}  // namespace gtav::script
