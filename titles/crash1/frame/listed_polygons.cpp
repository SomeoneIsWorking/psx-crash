#include "crash1/frame/listed_polygons.h"

#include "core.h"

#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <utility>

namespace crash1 {
namespace {

constexpr std::uint32_t kWorldShift = 12u;
constexpr std::uint32_t kPolygonMask = 0xFFFu;

} // namespace

void ListedPolygons::drew(Core &core, std::uint32_t list, const Worlds &worlds) {
  std::swap(before_, now_);
  now_.worlds = worlds;
  now_.entries.resize(core.mem_r32(list));
  for (std::size_t i = 0; i < now_.entries.size(); ++i) {
    now_.entries[i] = core.mem_r16(list + kEntries + static_cast<std::uint32_t>(i) * 2u);
  }
}

std::span<const std::uint16_t> ListedPolygons::both() {
  // The camera's zone can have changed, and the worlds' order in its table with it.
  std::array<std::uint32_t, kWorlds> indexNow{};
  for (std::uint32_t world = 0; world < kWorlds; ++world) {
    const auto at =
        before_.worlds[world] != 0u ? std::ranges::find(now_.worlds, before_.worlds[world]) : now_.worlds.end();
    indexNow[world] = static_cast<std::uint32_t>(at - now_.worlds.begin());
  }
  std::unordered_map<std::uint16_t, std::size_t> places;
  for (std::size_t i = 0; i < now_.entries.size(); ++i) {
    places.emplace(now_.entries[i], i + 1u);
  }
  // Each polygon only the tick before listed, with how many of the newest list's go before it.
  std::vector<std::pair<std::size_t, std::uint16_t>> gone;
  std::size_t after = 0;
  for (const std::uint16_t entry : before_.entries) {
    const std::uint32_t world = entry >> kWorldShift;
    if (world >= kWorlds || indexNow[world] == kWorlds) {
      continue;
    }
    const auto named = static_cast<std::uint16_t>((indexNow[world] << kWorldShift) | (entry & kPolygonMask));
    if (const auto at = places.find(named); at != places.end()) {
      after = at->second;
    } else {
      gone.emplace_back(after, named);
    }
  }
  both_.clear();
  if (gone.empty()) {
    return both_;
  }
  std::ranges::stable_sort(gone, {}, &std::pair<std::size_t, std::uint16_t>::first);
  auto next = gone.begin();
  for (std::size_t i = 0; i <= now_.entries.size(); ++i) {
    for (; next != gone.end() && next->first == i; ++next) {
      both_.push_back(next->second);
    }
    if (i < now_.entries.size()) {
      both_.push_back(now_.entries[i]);
    }
  }
  return both_;
}

} // namespace crash1
