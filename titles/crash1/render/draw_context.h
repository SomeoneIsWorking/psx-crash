// draw_context.h — Crash 1's current draw context (crash-bandicoot-decomp docs/notes/screen-culls.md, "The draw
// context"): its ordering table, its primitive buffer and the buffer's tail, for owners that link packets off the
// guest clock.
#pragma once

#include "host_packets.h"

#include <cstdint>

class Core;

namespace crash1 {

class DrawContext {
public:
  explicit DrawContext(Core &core);

  // The 2048-slot ordering table.
  std::uint32_t ot() const {
    return context_ + kOt;
  }
  static constexpr std::uint32_t kOtEntries = 0x800u;
  static constexpr std::uint32_t kOtBytes = kOtEntries * 4u;
  // The word holding the next free byte of the primitive buffer.
  std::uint32_t tailWord() const {
    return context_ + kPrimsTail;
  }
  std::uint32_t tail() const;
  // The word holding the next free byte, in the context.
  static constexpr std::uint32_t kPrimsTail = 0x78u;
  // One past the buffer's last byte; Gpu_SetupPrims sizes it by the level.
  std::uint32_t end() const {
    return end_;
  }
  // The buffer as the framework hands it over: the retail code never tests the tail against its end.
  psx::gpu::GuestPool pool() const;

private:
  static constexpr std::uint32_t kPrimsHead = 0x74u;
  static constexpr std::uint32_t kOt = 0x88u;

  Core &core_;
  std::uint32_t context_ = 0;
  std::uint32_t end_ = 0;
};

} // namespace crash1
