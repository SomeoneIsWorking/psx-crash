// moved_margins.h — a guest drawer's work past the 4:3 columns, taken from a run of it with the picture moved a margin
// aside: what the run linked, back in place, goes into the ordering table as host packets drawn in the margins only.
#pragma once

#include "host_packets.h"
#include "projected_vertex.h"

#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <string_view>
#include <vector>

class Core;

namespace psx::present {
class EmitMemory;
}

namespace crash {

// The longest packet a drawer links (Crash 3's fading triangle: two draw modes, a flat and a textured polygon).
inline constexpr std::uint32_t kMarginPacketWords = 16u;

struct MarginPacket {
  std::uint32_t before = 0; // the packet it is drawn ahead of, or the end of the table
  std::uint32_t slot = 0;   // the slot it was linked in
  std::uint32_t count = 0;
  std::uint32_t site = 0;
  std::array<std::uint32_t, kMarginPacketWords> words{};
  std::array<psx::gte::WordPlace, kMarginPacketWords> places{};

  [[nodiscard]] std::span<const std::uint32_t> view() const {
    return {words.data(), count};
  }
};

// A run's ordering table: `heads` are its slots' words before the run, `moved` the columns the picture stood to the
// right.
struct MovedRun {
  std::string_view name;
  std::uint32_t orderingTable = 0;
  std::span<const std::uint32_t> heads;
  int moved = 0;
};

// Whether every corner is left of the 4:3 picture, or every one right of it, so the retail column tests drop it.
[[nodiscard]] bool droppedAt43(std::span<const std::uint32_t> words);
// Whether every corner is inside its columns, so nothing of it is in a margin.
[[nodiscard]] bool insideOf43(std::span<const std::uint32_t> words);

// The packets the run linked that `wanted` takes (its address and words back in place), in walk order, appended to
// `out`. A draw mode goes with the first packet after it.
using Wanted = std::function<bool(std::uint32_t address, std::span<const std::uint32_t> words)>;
void collectMoved(const psx::present::EmitMemory &mem,
                  const MovedRun &run,
                  const Wanted &wanted,
                  std::vector<MarginPacket> &out);

void insertMargins(Core &core, std::uint32_t orderingTable, std::span<const MarginPacket> packets);

} // namespace crash
