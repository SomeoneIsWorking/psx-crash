#include "render/linked_worlds.h"

#include "core.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <optional>

namespace crash::world {
namespace {

// An NSF entry: its EID, and its items' addresses once in memory.
inline constexpr std::uint32_t kEntryId = 0x04u;
inline constexpr std::uint32_t kEntryItems = 0x10u;
// A name's first letter in an EID.
inline constexpr std::uint32_t kNameFirstShift = 25u;
// An NSD record: the entry (odd while it is not in memory) and its EID. The buckets hold record addresses by EID bits.
inline constexpr std::uint32_t kRecordEid = 0x04u;
inline constexpr std::uint32_t kNsdRecordBytes = 0x08u;
inline constexpr std::uint32_t kBucketShift = 15u;
inline constexpr std::uint32_t kBucketMask = 0xFFu;
inline constexpr std::uint32_t kLongestBucket = 0x400u;
// A zone's header: its world records (the first word the world), and the zones it links to.
inline constexpr std::uint32_t kWorldRecords = 0x04u;
inline constexpr std::uint32_t kWorldRecordBytes = 0x30u;
inline constexpr std::uint32_t kLinkCount = 0x190u;
inline constexpr std::uint32_t kLinks = 0x194u;
inline constexpr std::uint32_t kMaxLinks = 8u;
// A WGEO header: its position, and whether it is a backdrop.
inline constexpr std::uint32_t kHeaderBackdrop = 0x0Cu;
inline constexpr std::uint32_t kHeaderVertices = 0x10u;
inline constexpr std::uint32_t kHeaderTriangles = 0x14u;
// A WGEO entry's items after the header.
inline constexpr std::uint32_t kVertexItem = 1u;
inline constexpr std::uint32_t kTriangleItem = 2u;
inline constexpr std::uint32_t kQuadItem = 3u;
inline constexpr std::uint32_t kTextureItem = 4u;
inline constexpr std::uint32_t kColourItem = 5u;
inline constexpr std::uint32_t kAnimationItem = 6u;
// How far from the camera a world may lie on an axis: past it a vertex's halfword could wrap.
inline constexpr std::int32_t kFarthest = 0x6000;

struct Place {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::int32_t z = 0;
};

Place headerPlace(Core &core, std::uint32_t header) {
  return {.x = static_cast<std::int32_t>(core.mem_r32(header)),
          .y = static_cast<std::int32_t>(core.mem_r32(header + 4u)),
          .z = static_cast<std::int32_t>(core.mem_r32(header + 8u))};
}

std::uint32_t item(Core &core, std::uint32_t entry, std::uint32_t index) {
  return core.mem_r32(entry + kEntryItems + index * 4u);
}

bool sidePathName(Core &core, const Title &title, std::uint32_t eid) {
  const std::uint32_t letter = eid >> kNameFirstShift;
  return std::ranges::find(title.pathZones, letter) != title.pathZones.end() ||
         std::ranges::find(title.sideZones, SideZones{.level = core.mem_r32(title.levelId), .letter = letter}) !=
             title.sideZones.end();
}

// The camera's place, from a world of the zone that is in memory: its block holds its place less the camera's.
std::optional<Place> cameraPlace(Pass &pass, std::uint32_t records, std::uint32_t worlds) {
  Core &core = pass.core();
  for (std::uint32_t world = 0; world < worlds; ++world) {
    const std::uint32_t entry =
        loadedEntry(core, pass.title(), core.mem_r32(records + kWorldRecords + world * kWorldRecordBytes));
    if (entry == 0u) {
      continue;
    }
    const std::uint32_t at = scratch::kWorlds + world * kWorldBlockBytes;
    const std::uint32_t xy = pass.scratchWord(at + block::kOffsetXy);
    const Place place = headerPlace(core, item(core, entry, 0u));
    return Place{.x = place.x - static_cast<std::int16_t>(xy & 0xFFFFu),
                 .y = place.y - static_cast<std::int16_t>(xy >> 16),
                 .z = place.z - static_cast<std::int32_t>(pass.scratchWord(at + block::kOffsetZ))};
  }
  return std::nullopt;
}

std::optional<LinkedWorld> worldFrom(Core &core, std::uint32_t entry, const Place &camera) {
  LinkedWorld world{.header = item(core, entry, 0u)};
  if (core.mem_r32(world.header + kHeaderBackdrop) != 0u) {
    return std::nullopt;
  }
  Place place = headerPlace(core, world.header);
  place = {.x = place.x - camera.x, .y = place.y - camera.y, .z = place.z - camera.z};
  if (std::abs(place.x) > kFarthest || std::abs(place.y) > kFarthest || std::abs(place.z) > kFarthest) {
    return std::nullopt;
  }
  const auto put = [&](std::uint32_t offset, std::uint32_t value) {
    world.block[offset / 4u] = value;
  };
  put(block::kOffsetXy,
      ((static_cast<std::uint32_t>(place.y) & 0xFFFEu) << 16) | (static_cast<std::uint32_t>(place.x) & 0xFFFFu));
  put(block::kOffsetZ, static_cast<std::uint32_t>(place.z));
  put(block::kTriangles, item(core, entry, kTriangleItem) + core.mem_r32(world.header + kHeaderTriangles) * 4u);
  put(block::kQuads, item(core, entry, kQuadItem));
  put(block::kVertices, item(core, entry, kVertexItem) + core.mem_r32(world.header + kHeaderVertices) * 4u);
  put(block::kColours, item(core, entry, kColourItem));
  put(block::kAnimations, item(core, entry, kAnimationItem));
  put(block::kTextures, item(core, entry, kTextureItem));
  return world;
}

// The zones `from` links to that lie on a side path, added once each.
void addLinks(Core &core, const Title &title, std::uint32_t from, std::vector<std::uint32_t> &zones) {
  const std::uint32_t header = item(core, from, 0u);
  const std::uint32_t links = std::min(core.mem_r32(header + kLinkCount), kMaxLinks);
  for (std::uint32_t link = 0; link < links; ++link) {
    const std::uint32_t zone = loadedEntry(core, title, core.mem_r32(header + kLinks + link * 4u));
    if (zone != 0u && sidePathName(core, title, core.mem_r32(zone + kEntryId)) &&
        std::ranges::find(zones, zone) == zones.end()) {
      zones.push_back(zone);
    }
  }
}

} // namespace

std::uint32_t loadedEntry(Core &core, const Title &title, std::uint32_t reference) {
  if (reference == 0u) {
    return 0u;
  }
  std::uint32_t record = reference;
  if ((reference & 1u) != 0u) {
    const std::uint32_t buckets = core.mem_r32(title.nsdBuckets);
    record = core.mem_r32(buckets + ((reference >> kBucketShift) & kBucketMask) * 4u);
    std::uint32_t steps = 0;
    while (core.mem_r32(record + kRecordEid) != reference) {
      record += kNsdRecordBytes;
      if (++steps == kLongestBucket) {
        return 0u;
      }
    }
  }
  const std::uint32_t entry = core.mem_r32(record);
  return (entry & 1u) == 0u ? entry : 0u;
}

bool onSidePath(Core &core, const Title &title) {
  return sidePathName(core, title, core.mem_r32(core.mem_r32(title.currentZone) + kEntryId));
}

std::vector<LinkedWorld> linkedWorlds(Pass &pass, std::uint32_t records) {
  Core &core = pass.core();
  const Title &title = pass.title();
  std::vector<LinkedWorld> found;
  if (title.nsdBuckets == 0u || !onSidePath(core, title)) {
    return found;
  }
  const std::uint32_t worlds = core.mem_r32(records);
  const std::optional<Place> camera = cameraPlace(pass, records, worlds);
  if (!camera) {
    return found;
  }
  // The zones next to this one and those next to them: the wide picture reaches a zone and a half to a side.
  std::vector<std::uint32_t> zones{core.mem_r32(title.currentZone)};
  addLinks(core, title, zones.front(), zones);
  const std::size_t near = zones.size();
  for (std::size_t zone = 1; zone < near; ++zone) {
    addLinks(core, title, zones[zone], zones);
  }
  std::vector<std::uint32_t> seen;
  for (const std::uint32_t zone : zones) {
    const std::uint32_t header = item(core, zone, 0u);
    const std::uint32_t named = std::min(core.mem_r32(header), kMaxWorlds);
    for (std::uint32_t world = 0; world < named; ++world) {
      const std::uint32_t entry =
          loadedEntry(core, title, core.mem_r32(header + kWorldRecords + world * kWorldRecordBytes));
      if (entry == 0u || std::ranges::find(seen, entry) != seen.end()) {
        continue;
      }
      seen.push_back(entry);
      if (zone == zones.front() || worlds + found.size() >= kMaxWorlds) {
        continue;
      }
      if (const std::optional<LinkedWorld> linked = worldFrom(core, entry, *camera)) {
        found.push_back(*linked);
      }
    }
  }
  return found;
}

} // namespace crash::world
