#include "gool/early_fruit.h"

#include "core.h"
#include "guest_widescreen_projection.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/runtime.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace crash {
namespace {

constexpr const char *kOwner = "crash::EarlyFruit";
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

// A row of the queue: the entity, its object, and what is to be done. The queue has 53 rows and no check of its own; a
// bonus stage uses 36.
constexpr std::uint32_t kQueueRow = 0xCu;
constexpr std::uint32_t kAction = 8u;
constexpr std::uint32_t kKill = 0x13Bu;
constexpr std::uint32_t kSpawn = 0x13Cu;
constexpr std::uint32_t kMostRows = 50u;
constexpr std::uint32_t kEntryItems = 0x10u;

// An entity's flags, a word for each id. The game uses the low bits only.
constexpr std::uint32_t kFlagWords = 0x400u;
constexpr std::uint32_t kSpawned = 1u;
constexpr std::uint32_t kSpawnedOrTaken = 3u;
constexpr std::uint32_t kEarly = 0x80000000u; // spawned by this owner, and no list of the game has named it since

// The zone's header.
constexpr std::uint32_t kInfoCount = 0x184u;
constexpr std::uint32_t kCameraCount = 0x188u;
constexpr std::uint32_t kEntityCount = 0x18Cu;
constexpr std::uint32_t kZoneCount = 0x190u;
constexpr std::uint32_t kZones = 0x194u;

constexpr std::uint32_t kSibling = 0x48u;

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

// The entities the camera path's lists give to the next nodes ahead and behind.
std::vector<std::uint32_t> soon(Core &core, const EarlyFruitFacts &facts) {
  std::vector<std::uint32_t> entities;
  const std::uint32_t path = core.mem_r32(facts.cameraPath);
  if (path != 0u) {
    const auto node = static_cast<std::int32_t>(core.mem_r32(facts.cameraNode));
    addListed(core, path, kComingAhead, node + 1, node + kNodesAhead, entities);
    addListed(core, path, kLeavingBehind, node - kNodesAhead, node - 1, entities);
  }
  return entities;
}

// Whether the entity is fruit of a loaded zone that is neither alive nor taken.
bool isWaitingFruit(Core &core, const EarlyFruitFacts &facts, std::uint32_t entity) {
  if ((core.mem_r32(facts.entityFlags + idOf(entity) * 4u) & kSpawnedOrTaken) != 0u) {
    return false;
  }
  const std::uint32_t current = core.mem_r32(core.mem_r32(facts.currentZone) + kEntryItems);
  if (zoneOf(entity) >= core.mem_r32(current + kZoneCount)) {
    return false;
  }
  // Closing no reference only tells whether the zone is loaded.
  const std::uint32_t slot = current + kZones + zoneOf(entity) * 4u;
  if (completeGuestCall(core, kOwner, facts.closeEntry, slot, 0u).value_or(0u) == 0u) {
    return false;
  }
  const std::uint32_t zone = completeGuestCall(core, kOwner, facts.openEntry, slot, 1u, 0u).value_or(kEveryKind);
  if (zone >= kEveryKind - 0xFFu || zone == 0u) {
    return false;
  }
  const std::uint32_t header = core.mem_r32(zone + kEntryItems);
  if (indexOf(entity) >= core.mem_r32(header + kEntityCount)) {
    return false;
  }
  const std::uint32_t item =
      core.mem_r32(zone + kEntryItems +
                   (core.mem_r32(header + kInfoCount) + core.mem_r32(header + kCameraCount) + indexOf(entity)) * 4u);
  const std::optional<Property> type = property(core, item, kType);
  return type && core.mem_r32(type->values) == facts.fruit;
}

bool hasSpareObjects(Core &core, const EarlyFruitFacts &facts) {
  std::uint32_t free = 0;
  for (std::uint32_t object = core.mem_r32(facts.freeList); object != 0u && free < kSpareObjects; ++free) {
    object = core.mem_r32(object + kSibling);
  }
  return free >= kSpareObjects;
}

std::vector<std::uint32_t> queued(Core &core, const EarlyFruitFacts &facts) {
  std::vector<std::uint32_t> entities(core.mem_r32(facts.queueCount));
  for (std::uint32_t i = 0; i < entities.size(); ++i) {
    entities[i] = core.mem_r32(facts.queue + i * kQueueRow);
  }
  return entities;
}

// A checkpoint's restart queues the death of every row, with the camera still where Crash died. An empty queue is a
// level that opens or closes.
bool cameraMoved(Core &core, const EarlyFruitFacts &facts) {
  const std::uint32_t rows = core.mem_r32(facts.queueCount);
  for (std::uint32_t i = 0; i < rows; ++i) {
    if (core.mem_r32(facts.queue + i * kQueueRow + kAction) == kKill) {
      return false;
    }
  }
  return rows != 0u && core.mem_r32(facts.currentZone) != 0u;
}

struct Order {
  std::uint32_t entity;
  std::uint32_t action;
};

// The deaths of the early fruit that is not among `next`, and the marks of what the game holds or lost taken off.
std::vector<Order> leftBehind(Core &core, const EarlyFruitFacts &facts, std::span<const std::uint32_t> next) {
  std::vector<Order> orders;
  const std::vector<std::uint32_t> held = queued(core, facts);
  for (std::uint32_t id = 0; id < kFlagWords; ++id) {
    const std::uint32_t at = facts.entityFlags + id * 4u;
    const std::uint32_t flags = core.mem_r32(at);
    if ((flags & kEarly) == 0u) {
      continue;
    }
    const std::uint32_t entity = id << 8u;
    if ((flags & kSpawned) == 0u || names(held, entity)) {
      core.mem_w32(at, flags & ~kEarly);
    } else if (!names(next, entity)) {
      orders.push_back({.entity = entity, .action = kKill});
    }
  }
  return orders;
}

void addComing(Core &core, const EarlyFruitFacts &facts, std::span<const std::uint32_t> next, std::vector<Order> &to) {
  std::vector<std::uint32_t> known = queued(core, facts);
  for (const std::uint32_t entity : next) {
    if (names(known, entity) || !isWaitingFruit(core, facts, entity)) {
      continue;
    }
    if (!hasSpareObjects(core, facts)) {
      return;
    }
    known.push_back(entity);
    to.push_back({.entity = entity, .action = kSpawn});
  }
}

} // namespace

void EarlyFruit::registerOverrides(Core &core, const EarlyFruitFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.runQueue, kOwner, runQueue);
}

// The game's own rows first, then this owner's in a run of their own, whose rows go again at once: the game finds an
// entity without a row by its id.
void EarlyFruit::runQueue(Core *host) {
  Core &core = *host;
  const EarlyFruitFacts &facts = *titleFacts(core).earlyFruit;
  if (core.r[psx::cpu::kA1] != kEveryKind || core.writeRollback.armed()) {
    (void)psx::cpu::callOriginalOrPropagate(core, facts.runQueue);
    return;
  }
  const R3000 called = static_cast<const R3000 &>(core);
  const bool ahead = psx::present::frameWindows(core).drawn.total() != 0 && cameraMoved(core, facts);
  if (!completeOriginal(core, facts.runQueue)) {
    return;
  }
  const std::vector<std::uint32_t> next = ahead ? soon(core, facts) : std::vector<std::uint32_t>{};
  std::vector<Order> orders = leftBehind(core, facts, next);
  addComing(core, facts, next, orders);
  static_cast<R3000 &>(core) = called;
  const std::uint32_t rows = core.mem_r32(facts.queueCount);
  if (rows >= kMostRows || orders.empty()) {
    return;
  }
  orders.resize(std::min<std::size_t>(orders.size(), kMostRows - rows));
  for (std::uint32_t i = 0; i < orders.size(); ++i) {
    const std::uint32_t row = facts.queue + (rows + i) * kQueueRow;
    core.mem_w32(row, orders[i].entity);
    core.mem_w32(row + 4u, 0u);
    core.mem_w32(row + kAction, orders[i].action);
  }
  core.mem_w32(facts.queueCount, rows + static_cast<std::uint32_t>(orders.size()));
  if (!completeOriginal(core, facts.runQueue)) {
    return;
  }
  core.mem_w32(facts.queueCount, rows);
  std::uint32_t spawned = 0;
  for (const Order &order : orders) {
    const std::uint32_t at = facts.entityFlags + idOf(order.entity) * 4u;
    const std::uint32_t flags = core.mem_r32(at);
    if (order.action == kSpawn && (flags & kSpawned) != 0u) {
      core.mem_w32(at, flags | kEarly);
      ++spawned;
    }
  }
  lucent::debug("crash-fruit",
                "node {}: {} fruit spawned ahead, {} left behind, {} rows",
                core.mem_r32(facts.cameraNode),
                spawned,
                std::ranges::count(orders, kKill, &Order::action),
                rows);
}

} // namespace crash
