#include "render/far_colour.h"

#include "core.h"

namespace crash {
namespace {

constexpr std::uint32_t kShiny = 4u;
constexpr std::uint32_t kShinyTurned = 5u;

} // namespace

void setFarColour(Core &core, const FarColourFacts &facts, std::uint32_t object, std::uint32_t packet) {
  const std::uint32_t shade = core.mem_r8(object + facts.shade);
  if ((shade != kShiny && shade != kShinyTurned) || core.mem_r16(object + facts.tint) != 0u) {
    return;
  }
  // As Gfx_QueueObject packs it: 24.4 components, red highest.
  const auto component = [&](std::uint32_t index) {
    return static_cast<std::uint32_t>(static_cast<std::int16_t>(core.mem_r16(object + facts.farColour + index * 2u)));
  };
  core.mem_w32(packet + facts.packetWord, (component(0) << 20) | (component(1) << 12) | (component(2) << 4));
}

} // namespace crash
