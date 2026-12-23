#include "crash1/input/bios_pad_input.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"

namespace crash1::bios_pad_input {
namespace {

constexpr std::uint16_t toBiosHalfword(std::uint16_t activeLowButtons) {
  return static_cast<std::uint16_t>((activeLowButtons << 8u) | (activeLowButtons >> 8u));
}

} // namespace

std::uint32_t wordAddress() {
  return exe::g_pad_mode_state;
}

void publishPrimary(Core &core, std::uint16_t activeLowButtons) {
  const std::uint32_t primary = static_cast<std::uint32_t>(toBiosHalfword(activeLowButtons));
  core.mem_w32(wordAddress(), (static_cast<std::uint32_t>(kDisconnectedPort) << 16u) | primary);
}

} // namespace crash1::bios_pad_input
