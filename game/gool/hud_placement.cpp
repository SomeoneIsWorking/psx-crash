#include "gool/hud_placement.h"

#include "core.h"
#include "guest_widescreen_projection.h"

#include <algorithm>
#include <cmath>
#include <lucent/log.h>

namespace crash {
namespace {

constexpr lucent::Channel kChannel{"hud"};

// An NSF entry's id.
constexpr std::uint32_t kEntryId = 0x4u;
constexpr double kPositionOne = 256.0;
// A live object's first word; a list of objects, the other parent there is, holds another.
constexpr std::uint32_t kLiveObject = 1u;
constexpr unsigned kSubtypes = 64;
// The touch layouts' spin button reaches this far into the 4:3 picture's lower right, below this height.
constexpr int kThumbColumns = 48;
constexpr double kThumbTop = -40.0;

bool in(std::uint64_t set, std::uint32_t subtype) {
  return subtype < kSubtypes && ((set >> subtype) & 1u) != 0u;
}

// The touch controls show in a wide picture: its margins are theirs.
bool touchHasMargins(Core &core) {
  return psx::present::hudMargins(core).total() == 0 && psx::present::frameWindows(core).drawn.total() != 0;
}

// The move between `from` and `to` once `left` of the way's `whole` distance is still to go.
int arrived(int from, int to, double left, double whole) {
  const double done = whole > 0.0 ? std::clamp(1.0 - left / whole, 0.0, 1.0) : 1.0;
  return static_cast<int>(std::lround(from + (to - from) * done));
}

} // namespace

HudPlacement::Point HudPlacement::pointAt(Core &core, std::uint32_t address) const {
  const auto coordinate = [&core](std::uint32_t at) {
    return static_cast<std::int32_t>(core.mem_r32(at)) / kPositionOne;
  };
  return {.x = coordinate(address), .y = coordinate(address + 4u)};
}

std::uint32_t HudPlacement::entryOf(Core &core, std::uint32_t object) const {
  return core.mem_r32(core.mem_r32(object + facts_.exec) + kEntryId);
}

std::optional<int> HudPlacement::elementShift(Core &core, std::uint32_t object) const {
  const std::uint32_t eid = entryOf(core, object);
  const auto element = std::ranges::find(facts_.elements, eid, &HudFacts::Element::eid);
  if (element == facts_.elements.end()) {
    return std::nullopt;
  }
  const std::uint32_t subtype = core.mem_r16(object + facts_.subtype);
  if (in(element->following, subtype)) {
    const std::uint32_t creator = core.mem_r32(object + facts_.creator);
    return creator == 0u ? std::nullopt : elementShift(core, creator);
  }
  if (!in(element->standing, subtype)) {
    return std::nullopt;
  }
  using psx::present::HudRow;
  const auto [x, y] = pointAt(core, object + facts_.position);
  const psx::present::HorizontalMargins margins = psx::present::hudMargins(core, y > 0.0 ? HudRow::Top : HudRow::Other);
  if (x > 0.0 && y < kThumbTop && touchHasMargins(core)) {
    return -kThumbColumns;
  }
  return x < 0.0 ? -margins.left : x > 0.0 ? margins.right : 0;
}

std::optional<HudPlacement::Flight> HudPlacement::flightStart(Core &core, std::uint32_t object) {
  const std::uint32_t since = core.mem_r32(object + facts_.stateTime);
  auto flight = std::ranges::find(flights_, object, &Flight::object);
  if (flight != flights_.end() && flight->since == since) {
    return *flight;
  }
  if (core.writeRollback.armed()) {
    return std::nullopt;
  }
  if (flight == flights_.end()) {
    flight = flights_.insert(flight, {.object = object});
  }
  flight->since = since;
  flight->start = pointAt(core, object + facts_.position);
  const std::uint32_t spawner = core.mem_r32(object + facts_.parent);
  flight->from = core.mem_r32(spawner) == kLiveObject ? elementShift(core, spawner).value_or(0) : 0;
  return *flight;
}

int HudPlacement::shift(Core &core, std::uint32_t object) {
  const psx::present::HorizontalMargins margins = psx::present::hudMargins(core);
  if (margins.total() == 0 && !touchHasMargins(core)) {
    return 0;
  }
  const std::uint32_t eid = entryOf(core, object);
  const std::uint32_t subtype = core.mem_r16(object + facts_.subtype);
  int columns = 0;
  if (const auto &arrival = facts_.arrival; arrival && eid == arrival->eid && subtype == arrival->subtype) {
    if (core.mem_r8(object + arrival->projection) == arrival->screenProjection) {
      const double rest = arrival->restY / kPositionOne;
      if (const auto start = flightStart(core, object)) {
        const double y = pointAt(core, object + facts_.position).y;
        columns = arrived(0, margins.right, std::abs(y - rest), std::abs(start->start.y - rest));
      }
    }
  } else if (eid == facts_.pickup.eid) {
    const std::uint32_t counter = core.mem_r32(object + facts_.creator);
    if (core.mem_r32(object + facts_.state) == facts_.pickup.state && counter != 0u) {
      const int whole = elementShift(core, counter).value_or(0);
      if (const auto start = flightStart(core, object); start && whole != 0) {
        const Point end{.x = pointAt(core, counter + facts_.position).x, .y = pointAt(core, object + facts_.target).y};
        const Point now = pointAt(core, object + facts_.position);
        columns = arrived(start->from,
                          whole,
                          std::hypot(now.x - end.x, now.y - end.y),
                          std::hypot(start->start.x - end.x, start->start.y - end.y));
      }
    }
  } else {
    columns = elementShift(core, object).value_or(0);
  }
  if (columns != 0) {
    lucent::debug(kChannel,
                  "0x{:08X} entry 0x{:08X} subtype {} at {} moves {} columns",
                  object,
                  eid,
                  subtype,
                  pointAt(core, object + facts_.position).x,
                  columns);
  }
  return columns;
}

} // namespace crash
