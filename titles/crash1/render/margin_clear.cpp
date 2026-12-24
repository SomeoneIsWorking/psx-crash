#include "crash1/render/margin_clear.h"

#include "core.h"
#include "crash1/frame/frame_facts.h"
#include "crash1/render/draw_context.h"
#include "game.h"
#include "host_packets.h"
#include "render/world_screen.h"

#include <array>
#include <cstdint>
#include <span>
#include <utility>

namespace crash1 {
namespace {

// POLY_F4, black. The draw offset is the centre of the 512 x 240 buffer.
constexpr std::uint32_t kBlackQuad = 0x28000000u;
constexpr std::int32_t kHalfWidth = crash::world::kScreenColumns / 2;
constexpr std::int32_t kHalfHeight = 120;

std::uint32_t corner(std::int32_t x, std::int32_t y) {
  return (static_cast<std::uint32_t>(x) & 0xFFFFu) | static_cast<std::uint32_t>(y) << 16;
}

} // namespace

void clearMargins(Core &core) {
  const psx::present::CullWindow canvas =
      psx::present::recordCanvasColumns(core.game->guestDisplay.plan(), crash::world::kScreenColumns);
  if ((core.mem_r32(frame_facts::kFrameFlags) & frame_facts::kNoBackdrop) == 0u) {
    return;
  }
  const std::uint32_t ot = DrawContext(core).ot();
  for (const auto &[left, right] : {std::pair{canvas.left, 0}, std::pair{crash::world::kScreenColumns, canvas.right}}) {
    if (left >= right) {
      continue;
    }
    const std::array<std::uint32_t, 5> words{kBlackQuad,
                                             corner(left - kHalfWidth, -kHalfHeight),
                                             corner(right - kHalfWidth, -kHalfHeight),
                                             corner(left - kHalfWidth, kHalfHeight),
                                             corner(right - kHalfWidth, kHalfHeight)};
    const std::array<psx::gte::WordPlace, words.size()> places{};
    core.hostPackets.insertBefore(
        core, ot, ot, {.words = std::span(words), .places = std::span(places), .marginsOnly = true}, 0u);
  }
}

} // namespace crash1
