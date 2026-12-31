#include "debug/camera_flight.h"

#include "core.h"
#include "game.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/guest_stack_buffer.h"
#include "runtime/runtime.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <utility>

namespace crash {
namespace {

constexpr const char *kOwner = "crash::CameraFlight";
constexpr char kLetters[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_!";
constexpr std::uint32_t kLetterMask = 0x3Fu;
constexpr std::uint32_t kZoneLetter = 61; // Z, the last of a zone's name

constexpr std::uint32_t kEntryItems = 0x10u;
constexpr std::uint32_t kInfoCount = 0x184u;
constexpr std::uint32_t kCameraCount = 0x188u;
constexpr std::uint32_t kPathItems = 3u; // of each camera path
constexpr unsigned kNodeShift = 8u;
constexpr std::uint32_t kZoneCount = 0x190u;
constexpr std::uint32_t kZoneIds = 0x194u;
constexpr std::uint32_t kEntryId = 4u;
// Each node passed queues what it brings to life and what it ends, and that queue has 53 rows and no check.
constexpr std::uint32_t kNodesAFrame = 3u;
constexpr std::uint32_t kLastNode = 0x7FFFu; // the game stops at the path's own last

// A path's links to others, a row for each node that has some.
constexpr std::uint32_t kPropertyCount = 0xCu;
constexpr std::uint32_t kProperties = 0x10u;
constexpr std::uint32_t kPropertyData = 0xCu;
constexpr std::uint32_t kPropertyBytes = 8u;
constexpr std::uint32_t kRowLengths = 0x40u;
constexpr std::uint32_t kRowNodes = 0x20u;
constexpr std::uint32_t kLinks = 0x109u;
constexpr std::uint32_t kLinkBytes = 4u;

// A checkpoint's place.
constexpr std::uint32_t kPlaceZone = 0x24u;
constexpr std::uint32_t kPlacePath = 0x28u;
constexpr std::uint32_t kPlaceProgress = 0x2Cu;

constexpr std::uint32_t kNoEntry = 0xFFFFFF00u; // an entry call's error codes lie above
constexpr std::uint32_t kDone = 0xFFFFFF01u;

std::string nameOf(EntryId id) {
  std::string name(5, ' ');
  for (std::size_t i = 0; i < name.size(); ++i) {
    name[i] = kLetters[(id >> (25u - 6u * i)) & kLetterMask];
  }
  return name;
}

struct RawLink {
  std::uint32_t node;
  std::uint32_t side; // 1 the other's first node
  std::uint32_t path;
  std::uint32_t zone; // its place among the zone's own list
};

std::vector<RawLink> linksOf(const Bytes &item) {
  std::vector<RawLink> links;
  for (std::uint32_t i = 0; i < item.u16(kPropertyCount); ++i) {
    const std::uint32_t at = kProperties + i * kPropertyBytes;
    if (item.u16(at) != kLinks) {
      continue;
    }
    const std::uint32_t layout = item.u8(at + 4u);
    const std::uint32_t rows = item.u16(at + 6u);
    const std::uint32_t lengths = kPropertyData + item.u16(at + 2u);
    const bool each = (layout & kRowLengths) != 0u;
    const std::uint32_t nodes = lengths + (each ? rows * 2u : 2u);
    const bool hasNodes = (layout & kRowNodes) != 0u;
    std::uint32_t value = ((hasNodes ? nodes + rows * 2u : nodes) + 3u) & ~3u;
    for (std::uint32_t row = 0; row < rows; ++row) {
      const std::uint32_t node = hasNodes ? item.u16(nodes + row * 2u) : 0u;
      for (std::uint32_t n = item.u16(lengths + (each ? row * 2u : 0u)); n != 0u; --n, value += kLinkBytes) {
        links.push_back(
            {.node = node, .side = item.u8(value), .path = item.u8(value + 1u), .zone = item.u8(value + 2u)});
      }
    }
  }
  return links;
}

} // namespace

std::optional<std::size_t> CameraFlight::trackOf(const Path &path) const {
  const auto found = std::ranges::find(tracks_, path, &Track::path);
  return found == tracks_.end() ? std::nullopt : std::optional(static_cast<std::size_t>(found - tracks_.begin()));
}

void CameraFlight::readTracks(Core &core) {
  const std::uint32_t level = core.mem_r32(titleFacts(core).frame.sceneIdAddress);
  if (level_ == level) {
    return;
  }
  level_ = level;
  zones_.clear();
  tracks_.clear();
  LevelFile file(core.game->disc, lucent::format("\\S{:X}\\S{:07X}", level >> 4u, level));
  for (const EntryId id : file.entries()) {
    if (((id >> 1u) & kLetterMask) != kZoneLetter) {
      continue;
    }
    const std::uint32_t paths = file.item(id, 0).u32(kCameraCount) / kPathItems;
    for (std::uint32_t path = 0; path < paths; ++path) {
      tracks_.push_back({.path = {.zone = id, .index = path}, .links = {}});
    }
    if (paths != 0u) {
      zones_.push_back(id);
    }
  }
  for (Track &track : tracks_) {
    const Bytes header = file.item(track.path.zone, 0);
    for (const RawLink &link :
         linksOf(file.item(track.path.zone, header.u32(kInfoCount) + track.path.index * kPathItems))) {
      const Path to{.zone = header.u32(kZoneIds + link.zone * 4u), .index = link.path};
      const std::optional<std::size_t> found = link.zone < header.u32(kZoneCount) ? trackOf(to) : std::nullopt;
      if (found) {
        track.links.push_back({.node = link.node, .to = *found, .toStart = link.side == 1u});
      }
    }
  }
}

std::string CameraFlight::list(Core &core) {
  readTracks(core);
  std::string text = lucent::format("{} zones:", zones_.size());
  for (const EntryId zone : zones_) {
    text += lucent::format(" {}:{}", nameOf(zone), std::ranges::count(tracks_, zone, [](const Track &track) {
                             return track.path.zone;
                           }));
  }
  return text;
}

std::optional<std::size_t> CameraFlight::current(Core &core) const {
  const CameraFlightFacts &facts = *titleFacts(core).cameraFlight;
  const std::uint32_t zone = core.mem_r32(facts.currentZone);
  const std::uint32_t path = core.mem_r32(facts.cameraPath);
  if (zone == 0u || path == 0u) {
    return std::nullopt;
  }
  const EntryId id = core.mem_r32(zone + kEntryId);
  const std::uint32_t first = core.mem_r32(core.mem_r32(zone + kEntryItems) + kInfoCount);
  for (std::size_t i = 0; i < tracks_.size(); ++i) {
    if (tracks_[i].path.zone == id &&
        core.mem_r32(zone + kEntryItems + (first + tracks_[i].path.index * kPathItems) * 4u) == path) {
      return i;
    }
  }
  return std::nullopt;
}

std::vector<CameraFlight::Link> CameraFlight::way(std::size_t from, std::size_t to) const {
  struct Reached {
    std::size_t from;
    Link by;
  };
  std::vector<std::optional<Reached>> reached(tracks_.size());
  std::vector<std::size_t> next{from};
  for (std::size_t i = 0; i < next.size() && !reached[to]; ++i) {
    for (const Link &link : tracks_[next[i]].links) {
      if (link.to != from && !reached[link.to]) {
        reached[link.to] = Reached{.from = next[i], .by = link};
        next.push_back(link.to);
      }
    }
  }
  std::vector<Link> links;
  for (std::size_t at = to; at != from && reached[at]; at = reached[at]->from) {
    links.push_back(reached[at]->by);
  }
  std::ranges::reverse(links);
  return links;
}

std::string CameraFlight::arm(Core &core, std::uint32_t zone, std::uint32_t path, std::uint32_t node) {
  readTracks(core);
  const std::optional<std::size_t> to =
      zone < zones_.size() ? trackOf({.zone = zones_[zone], .index = path}) : std::nullopt;
  const std::optional<std::size_t> from = current(core);
  if (!to || !from) {
    return "refused: no such camera path; `zones` lists them";
  }
  if (!frozen_) {
    frozen_ = true;
    psx::cpu::installNativeOverride(
        core, titleFacts(core).cameraFlight->updateObject, "crash::CameraFlight::updateObject", updateObject);
  }
  place_ = Place{.track = *to, .node = node};
  const std::size_t paths = way(*from, *to).size();
  if (paths == 0u && *from != *to) {
    restart_ = true;
    return lucent::format("ok: no way leads to {} path {}; the level starts again there", nameOf(zones_[zone]), path);
  }
  return lucent::format("ok: {} paths on to {} path {} node {}", paths, nameOf(zones_[zone]), path, node);
}

bool CameraFlight::move(Core &core, std::size_t track, std::uint32_t node) {
  const CameraFlightFacts &facts = *titleFacts(core).cameraFlight;
  const Path &to = tracks_[track].path;
  const GuestStackBuffer id(core, 4u);
  core.mem_w32(id.address(), to.zone);
  const std::uint32_t zone = completeGuestCall(core, kOwner, facts.openEntry, id.address(), 1u, 1u).value_or(kNoEntry);
  if (zone >= kNoEntry || zone == 0u) {
    lucent::warn("crash-fly", "zone {} did not load", nameOf(to.zone));
    return false;
  }
  const std::uint32_t first = core.mem_r32(core.mem_r32(zone + kEntryItems) + kInfoCount);
  const std::uint32_t path = core.mem_r32(zone + kEntryItems + (first + to.index * kPathItems) * 4u);
  (void)completeGuestCall(core, kOwner, facts.moveCamera, zone, path, node << kNodeShift, 0u);
  (void)completeGuestCall(core, kOwner, facts.closeEntry, id.address(), 1u);
  return true;
}

std::optional<bool> CameraFlight::moveAlong(Core &core, std::size_t track, std::uint32_t node) {
  const std::uint32_t at = core.mem_r32(titleFacts(core).cameraFlight->cameraNode);
  const std::uint32_t next =
      at < node ? std::min(node, at + kNodesAFrame) : std::max(node, at - std::min(at, kNodesAFrame));
  return move(core, track, next) ? std::optional(next == node) : std::nullopt;
}

// The game's own restart, which alone drops all of the zone left behind.
void CameraFlight::restart(Core &core, const Place &place) const {
  const CameraFlightFacts &facts = *titleFacts(core).cameraFlight;
  core.mem_w32(facts.checkpoint + kPlaceZone, tracks_[place.track].path.zone);
  core.mem_w32(facts.checkpoint + kPlacePath, tracks_[place.track].path.index);
  core.mem_w32(facts.checkpoint + kPlaceProgress, place.node << kNodeShift);
  (void)completeGuestCall(core, kOwner, facts.loadCheckpoint, facts.checkpoint);
}

bool CameraFlight::hold(Core &core) {
  if (!place_ || core.writeRollback.armed()) {
    return false;
  }
  const std::optional<std::size_t> from = current(core);
  if (level_ != core.mem_r32(titleFacts(core).frame.sceneIdAddress) || !from) {
    stop();
    return false;
  }
  if (std::exchange(restart_, false)) {
    restart(core, *place_);
    core.r[psx::cpu::kV0] = 1u;
    return true;
  }
  const std::vector<Link> links = way(*from, place_->track);
  std::optional<bool> moved;
  if (!links.empty() || *from == place_->track) {
    moved = moveAlong(core, *from, links.empty() ? place_->node : links.front().node);
    if (moved == true && !links.empty()) {
      const bool crossed = move(core, links.front().to, links.front().toStart ? 0u : kLastNode);
      moved = crossed ? std::optional(true) : std::nullopt;
    }
  }
  if (!moved) {
    stop();
    return false;
  }
  core.r[psx::cpu::kV0] = 1u;
  return true;
}

void CameraFlight::updateObject(Core *host) {
  Core &core = *host;
  const CameraFlightFacts &facts = *titleFacts(core).cameraFlight;
  if (session(core).cameraFlight.place_ && core.r[psx::cpu::kA0] == core.mem_r32(facts.player)) {
    core.r[psx::cpu::kV0] = kDone;
    return;
  }
  (void)psx::cpu::callOriginalOrPropagate(core, facts.updateObject);
}

} // namespace crash
