#include "crash1/title/spare_column.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "crash1/render/draw_context.h"
#include "crash1/title/title_screen.h"
#include "guest_widescreen_projection.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "r3000.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace crash1 {
namespace {

using namespace psx::cpu;

constexpr std::string_view kOwner = "Crash 1 title picture";
constexpr std::uint32_t kEntry = exe::Title_Update;

// EngineMode25State: the picture's width in tiles and its scroll in pixels.
constexpr std::uint32_t kWidth = 0x0Cu;
constexpr std::uint32_t kScroll = 0x14u;
constexpr std::int32_t kTile = 16;
constexpr std::int32_t kCentre = 0x100;

// A tile (SPRT_16: command, position, texel) and the draw mode after it.
constexpr std::uint32_t kTileWords = 3u;
constexpr std::uint32_t kTileCommand = 0x7Cu;
constexpr std::uint32_t kRawTexture = 0x01u;

void update(Core *core) {
  const std::uint32_t ot = core->r[kA0];
  const DrawContext before(*core);
  const std::uint32_t first = before.tail();
  if (!callOriginalOrPropagate(*core, kEntry)) {
    return;
  }
  // A screen change loads and swaps buffers inside the call, and its picture is drawn by the next.
  const DrawContext after(*core);
  if (psx::present::frameWindows(*core).drawn.total() == 0 || after.tailWord() != before.tailWord()) {
    return;
  }
  const std::uint32_t state = core->mem_r32(title::kStatePointer);
  const std::int32_t right = static_cast<std::int32_t>(core->mem_r32(state + kWidth)) * kTile -
                             static_cast<std::int32_t>(core->mem_r32(state + kScroll)) - kCentre;
  const std::uint32_t end = after.tail();
  for (std::uint32_t packet = first; packet < end;) {
    const std::uint32_t words = core->mem_r32(packet) >> 24;
    if (words == kTileWords && (core->mem_r32(packet + 4u) >> 24 & ~kRawTexture) == kTileCommand &&
        static_cast<std::int16_t>(core->mem_r16(packet + 8u)) >= right) {
      constexpr std::array<std::uint32_t, kTileWords> kNothing{};
      core->hostPackets.replace(*core, ot, packet, kNothing);
    }
    packet += 4u + words * 4u;
  }
}

} // namespace

void SpareColumn::registerOverride(Core &core) {
  installNativeOverride(core, kEntry, kOwner, update);
}

} // namespace crash1
