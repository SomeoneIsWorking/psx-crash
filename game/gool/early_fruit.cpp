#include "gool/early_fruit.h"

#include "core.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstddef>
#include <optional>

namespace crash {
namespace {

constexpr std::uint32_t kEveryKind = 0xFFFFFFFFu;
constexpr std::int32_t kNodesAhead = 16;
// Objects the pool keeps free for what the level itself spawns.
constexpr std::uint32_t kSpareObjects = 32;

// A list's word for an entity: its index in the zone, its id, and the zone's place among the current zone's neighbours.
constexpr std::uint32_t kIdMask = 0x00FFFF00u;
constexpr std::uint32_t indexOf(std::uint32_t entity) {
  return entity >> 24u;
}
constexpr std::uint32_t idOf(std::uint32_t entity) {
  return (entity & kIdMask) >> 8u;
}
constexpr std::uint32_t zoneOf(std::uint32_t entity) {
  return entity & 0xFFu;
}

constexpr std::uint32_t kQueueRow = 0xCu;
constexpr std::uint32_t kEntryItems = 0x10u;

// The zone's header.
constexpr std::uint32_t kInfoCount = 0x184u;
constexpr std::uint32_t kCameraCount = 0x188u;
constexpr std::uint32_t kEntityCount = 0x18Cu;
constexpr std::uint32_t kZoneCount = 0x190u;
constexpr std::uint32_t kZones = 0x194u;

// The object's words.
constexpr std::uint32_t kLive = 1u;
constexpr std::uint32_t kSibling = 0x48u;
constexpr std::uint32_t kEntityId = 0xB8u;

// The entity item's properties.
constexpr std::uint32_t kPropertyCount = 0xCu;
constexpr std::uint32_t kProperties = 0x10u;
constexpr std::uint32_t kPropertyData = 0xCu;
constexpr std::uint32_t kPropertyBytes = 8u;
constexpr std::uint32_t kRowLengths = 0x40u;
constexpr std::uint32_t kRowNodes = 0x20u;
constexpr std::uint32_t kType = 0xA9u;
constexpr std::uint32_t kLeavingBehind = 0x13Bu; // of a node: killed as the camera goes on, spawned as it comes back
constexpr std::uint32_t kComingAhead = 0x13Cu;   // of a node: spawned as the camera goes on, killed as it comes back

struct Property {
  std::uint32_t rows;
  std::uint32_t lengths; // a halfword a row, or one for all
  bool lengthEach;
  std::uint32_t nodes; // a halfword a row, 0 without
  std::uint32_t values;

  [[nodiscard]] std::uint32_t length(Core &core, std::uint32_t row) const {
    return core.mem_r16(lengths + (lengthEach ? row * 2u : 0u));
  }
};

std::optional<Property> property(Core &core, std::uint32_t item, std::uint32_t id) {
  const std::uint32_t count = core.mem_r16(item + kPropertyCount);
  for (std::uint32_t i = 0; i < count; ++i) {
    const std::uint32_t at = item + kProperties + i * kPropertyBytes;
    if (core.mem_r16(at) != id) {
      continue;
    }
    const std::uint32_t layout = core.mem_r8(at + 4u);
    const std::uint32_t rows = core.mem_r16(at + 6u);
    const std::uint32_t lengths = item + kPropertyData + core.mem_r16(at + 2u);
    const bool each = (layout & kRowLengths) != 0u;
    const std::uint32_t nodes = lengths + (each ? rows * 2u : 2u);
    const bool hasNodes = (layout & kRowNodes) != 0u;
    const std::uint32_t values = ((hasNodes ? nodes + rows * 2u : nodes) + 3u) & ~3u;
    return Property{
        .rows = rows, .lengths = lengths, .lengthEach = each, .nodes = hasNodes ? nodes : 0u, .values = values};
  }
  return std::nullopt;
}

// Adds the entities a path lists for the nodes `first` to `last`.
void addListed(Core &core,
               std::uint32_t path,
               std::uint32_t list,
               std::int32_t first,
               std::int32_t last,
               std::vector<std::uint32_t> &entities) {
  const std::optional<Property> lists = property(core, path, list);
  if (!lists || lists->nodes == 0u) {
    return;
  }
  std::uint32_t at = lists->values;
  for (std::uint32_t row = 0; row < lists->rows; ++row) {
    const std::uint32_t length = lists->length(core, row);
    const auto node = static_cast<std::int32_t>(core.mem_r16(lists->nodes + row * 2u));
    for (std::uint32_t i = 0; node >= first && node <= last && i < length; ++i) {
      entities.push_back(core.mem_r32(at + i * 4u));
    }
    at += length * 4u;
  }
}

bool names(std::span<const std::uint32_t> entities, std::uint32_t entity) {
  return std::ranges::any_of(entities, [entity](std::uint32_t other) {
    return (other & kIdMask) == (entity & kIdMask);
  });
}

} // namespace

std::vector<std::uint32_t> EarlyFruit::soon(Core &core) const {
  std::vector<std::uint32_t> entities;
  const std::uint32_t path = core.mem_r32(facts_.cameraPath);
  if (path != 0u) {
    const auto node = static_cast<std::int32_t>(core.mem_r32(facts_.cameraNode));
    addListed(core, path, kComingAhead, node + 1, node + kNodesAhead, entities);
    addListed(core, path, kLeavingBehind, node - kNodesAhead, node - 1, entities);
  }
  return entities;
}

void EarlyFruit::retire(Core &core, std::span<const std::uint32_t> soon) {
  std::vector<std::uint32_t> listed;
  const std::uint32_t count = core.mem_r32(facts_.queueCount);
  for (std::uint32_t i = 0; i < count; ++i) {
    listed.push_back(core.mem_r32(facts_.queue + i * kQueueRow));
  }
  std::erase_if(early_, [&](const Spawned &fruit) {
    if (core.mem_r32(fruit.object) != kLive || core.mem_r32(fruit.object + kEntityId) != (fruit.entity & kIdMask) ||
        names(listed, fruit.entity)) {
      return true;
    }
    if (names(soon, fruit.entity)) {
      return false;
    }
    (void)completeGuestCall(core, "crash::EarlyFruit", facts_.kill, fruit.object, 1u);
    return true;
  });
}

bool EarlyFruit::spawn(Core &core, std::uint32_t entity) {
  if ((core.mem_r8(facts_.entityFlags + idOf(entity)) & 3u) != 0u) {
    return true;
  }
  const std::uint32_t current = core.mem_r32(core.mem_r32(facts_.currentZone) + kEntryItems);
  if (zoneOf(entity) >= core.mem_r32(current + kZoneCount)) {
    return true;
  }
  // Closing no reference only tells whether the zone is loaded.
  const std::uint32_t slot = current + kZones + zoneOf(entity) * 4u;
  if (completeGuestCall(core, "crash::EarlyFruit", facts_.closeEntry, slot, 0u).value_or(0u) == 0u) {
    return true;
  }
  const std::uint32_t zone =
      completeGuestCall(core, "crash::EarlyFruit", facts_.openEntry, slot, 1u, 0u).value_or(kEveryKind);
  if (zone >= kEveryKind - 0xFFu || zone == 0u) {
    return true;
  }
  const std::uint32_t header = core.mem_r32(zone + kEntryItems);
  if (indexOf(entity) >= core.mem_r32(header + kEntityCount)) {
    return true;
  }
  const std::uint32_t item =
      core.mem_r32(zone + kEntryItems +
                   (core.mem_r32(header + kInfoCount) + core.mem_r32(header + kCameraCount) + indexOf(entity)) * 4u);
  const std::optional<Property> type = property(core, item, kType);
  if (!type || core.mem_r32(type->values) != facts_.fruit) {
    return true;
  }
  std::uint32_t free = 0;
  for (std::uint32_t object = core.mem_r32(facts_.freeList); object != 0u && free < kSpareObjects; ++free) {
    object = core.mem_r32(object + kSibling);
  }
  if (free < kSpareObjects) {
    return false;
  }
  const std::uint32_t object =
      completeGuestCall(core, "crash::EarlyFruit", facts_.spawnEntity, zone, indexOf(entity)).value_or(0u);
  if (object != 0u && object < kEveryKind - 0xFFu) {
    early_.push_back({.entity = entity, .object = object});
    lucent::debug("crash-fruit",
                  "fruit {} spawned ahead at node {}, {} waiting for their lists",
                  idOf(entity),
                  core.mem_r32(facts_.cameraNode),
                  early_.size());
  }
  return true;
}

void EarlyFruit::lookAhead(Core &core) {
  // An empty queue: the level is closing, and its objects go with it.
  if (core.mem_r32(facts_.queueCount) == 0u || core.mem_r32(facts_.currentZone) == 0u) {
    early_.clear();
    return;
  }
  const std::vector<std::uint32_t> next = soon(core);
  retire(core, next);
  for (const std::uint32_t entity : next) {
    if (!spawn(core, entity)) {
      return;
    }
  }
}

void EarlyFruit::runQueue(Core *host) {
  Core &core = *host;
  EarlyFruit &owner = session(core).earlyFruit();
  const std::uint32_t entry = owner.facts_.runQueue;
  if (core.r[psx::cpu::kA1] != kEveryKind || core.writeRollback.armed()) {
    (void)psx::cpu::callOriginalOrPropagate(core, entry);
    return;
  }
  if (completeOriginal(core, entry)) {
    owner.lookAhead(core);
  }
}

void EarlyFruit::registerOverrides(Core &core, const EarlyFruitFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.runQueue, "crash::EarlyFruit::runQueue", runQueue);
}

} // namespace crash
