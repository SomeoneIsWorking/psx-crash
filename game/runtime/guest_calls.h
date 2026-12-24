#pragma once

#include "core.h"
#include "guest_call_site.h"
#include "r3000.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace crash {

// The original of the override at `entry`, run on past the turns it outlasts. False when it stopped at something the
// frame loop answers, a wait for the disc or a VBlank: that is then the caller's exit, and it returns at once.
bool completeOriginal(Core &core, std::uint32_t entry);

// A guest call of the port's own, run on past the turns it outlasts: v0, or nothing with the registers put back when it
// stopped to wait or never came back. A faulting instruction still ends the program.
std::optional<std::uint32_t> completeGuestCall(Core &core, std::string_view owner, psx::cpu::GuestCallSite call);

template <typename... Args>
std::optional<std::uint32_t>
completeGuestCall(Core &core, std::string_view owner, std::uint32_t entry, std::uint32_t first, Args... rest) {
  const std::array<std::uint32_t, 1 + sizeof...(Args)> arguments{first, static_cast<std::uint32_t>(rest)...};
  static_assert(arguments.size() <= 4u);
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    core.r[psx::cpu::kA0 + i] = arguments[i];
  }
  return completeGuestCall(core, owner, {entry, core.r[psx::cpu::kRa]});
}

} // namespace crash
