#include "render/world_margins.h"

#include "render/edge_mirror.h"
#include "render/linked_worlds.h"
#include "render/listed_cover.h"
#include "render/world_renderer.h"

#include "core.h"
#include "gte_control.h"
#include "gte_registers.h"
#include "guest_redraw.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/warn_once.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <lucent/log.h>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace crash::world {
namespace {

// A zone's entry id.
inline constexpr std::uint32_t kZoneId = 0x04u;
// The zone's world records (the core loop's copy into scratch::kWorlds): a count, then 0x30 bytes a world whose word
// 0x10 is its WGEO header.
inline constexpr std::uint32_t kZoneWorlds = 0x10u;
inline constexpr std::uint32_t kFirstRecord = 0x04u;
inline constexpr std::uint32_t kRecordBytes = 0x30u;
inline constexpr std::uint32_t kRecordHeader = 0x10u;
// The record's first word names the world's page table word once the level has met the world (an odd entry id before),
// and that word the entry while its page is loaded, whose first item is the header.
inline constexpr std::uint32_t kRecordReference = 0x00u;
inline constexpr std::uint32_t kEntryFirstItem = 0x10u;
// WGEO header: the triangle and quad counts (the core loop moves the triangle table's base by the first).
inline constexpr std::uint32_t kHeaderTriangles = 0x14u;
inline constexpr std::uint32_t kHeaderQuads = 0x18u;
// And the vertex count (the core loop moves the vertex table's base by it).
inline constexpr std::uint32_t kHeaderVertices = 0x10u;
// Set for a backdrop, a world that stands for the distance (its sky): it ends just outside the 4:3 view.
inline constexpr std::uint32_t kHeaderBackdrop = 0x0Cu;
// The retail screen's rows (world_screen.h, kScreenEnd's high half).
inline constexpr double kScreenRows = 217.0;
inline constexpr std::uint32_t kTableSlots = 0x800u;
inline constexpr double kWaveReach = 255.0;
inline constexpr std::uint32_t kHalfBits = 16u;
inline constexpr std::uint32_t kWordBits = 32u;
// A sort list entry: world in bits 13-15, an 11-bit index, so a table past 0x800 records is never listed.
inline constexpr std::uint32_t kEntryWorldShift = 13u;
inline constexpr std::uint32_t kEntryIndices = 0x800u;
inline constexpr std::uint32_t kListFirst = 4u;
// Which of a quad's triangles the list names.
inline constexpr std::uint8_t kQuadFirst = 1u;
inline constexpr std::uint8_t kQuadLast = 2u;
inline constexpr std::uint8_t kQuadWhole = kQuadFirst | kQuadLast;

constexpr lucent::Channel kChannel{"crashmargins"};

std::uint32_t linkOf(std::uint32_t word) {
  return (word & 0x00FFFFFFu) | 0x80000000u;
}

struct Listed {
  std::vector<std::uint8_t> triangles;
  std::vector<std::uint8_t> quads;
};

// Calls `use` with the list entry of each polygon of a world the list leaves out, or half quad.
template <typename Use> void eachLeftOut(const Listed &names, std::uint32_t bits, Use use) {
  for (std::uint32_t index = 0; index < names.triangles.size(); ++index) {
    if (names.triangles[index] == 0u) {
      use(bits | kKindTriangle | index);
    }
  }
  for (std::uint32_t index = 0; index < names.quads.size(); ++index) {
    switch (names.quads[index]) {
    case 0u:
      use(bits | kKindQuad | index);
      break;
    case kQuadFirst:
      use(bits | kKindQuadLast | index);
      break;
    case kQuadLast:
      use(bits | kKindQuadFirst | index);
      break;
    default:
      break;
    }
  }
}

// The same for each the list names, a quad whole.
template <typename Use> void eachListed(const Listed &names, std::uint32_t bits, Use use) {
  for (std::uint32_t index = 0; index < names.triangles.size(); ++index) {
    if (names.triangles[index] != 0u) {
      use(bits | kKindTriangle | index);
    }
  }
  for (std::uint32_t index = 0; index < names.quads.size(); ++index) {
    if (names.quads[index] != 0u) {
      use(bits | kKindQuad | index);
    }
  }
}

// Where the GTE's perspective transform (RTPS, sf = 1) can put a vertex moved by up to `reach` on each axis, in host
// arithmetic with a column of slack for the GTE's rounding: the pre-filter only, the mode's projector on the GTE
// still decides. `uncertain` when some point may lie nearer than H / 2 or past IR's range, where the GTE saturates;
// `behind` when every point does lie nearer than H / 2, which the GTE cannot divide by (Pass::projectable).
struct Spread {
  double left = 0.0;
  double right = 0.0;
  double top = 0.0;
  double bottom = 0.0;
  bool uncertain = false;
  bool behind = false;
};

class Perspective {
public:
  explicit Perspective(psx::cpu::Gte &engine) {
    psx::gte::RotationWords words{};
    for (std::uint32_t i = 0; i < words.size(); ++i) {
      words[i] = engine.readControl(psx::gte::kRotation + i);
    }
    rotation_ = psx::present::rotationMatrix(words);
    for (std::uint32_t axis = 0; axis < 3; ++axis) {
      translation_[axis] = static_cast<std::int32_t>(engine.readControl(psx::gte::kTranslationX + axis));
      for (std::uint32_t column = 0; column < 3; ++column) {
        rowReach_[axis] += std::abs(rotation_[axis][column]);
      }
    }
    offsetX_ = static_cast<std::int32_t>(engine.readControl(psx::gte::kOfx)) / kFixed;
    offsetY_ = static_cast<std::int32_t>(engine.readControl(psx::gte::kOfy)) / kFixed;
    h_ = static_cast<double>(engine.readControl(psx::gte::kH) & 0xFFFFu);
  }

  Spread spread(std::uint32_t xy, std::uint32_t z, double reach) const {
    const std::array<double, 3> vector{static_cast<double>(static_cast<std::int16_t>(xy & 0xFFFFu)),
                                       static_cast<double>(static_cast<std::int16_t>(xy >> 16)),
                                       static_cast<double>(static_cast<std::int16_t>(z & 0xFFFFu))};
    std::array<double, 3> centre{};
    std::array<double, 3> half{};
    for (std::uint32_t axis = 0; axis < 3; ++axis) {
      centre[axis] = translation_[axis];
      for (std::uint32_t column = 0; column < 3; ++column) {
        centre[axis] += rotation_[axis][column] * vector[column];
      }
      half[axis] = reach * rowReach_[axis] + 1.0;
    }
    Spread out;
    const double nearest = centre[2] - half[2];
    if (centre[2] + half[2] < h_ / 2.0 - 1.0) {
      out.behind = true;
      return out;
    }
    if (nearest <= h_ / 2.0 + 1.0 || std::abs(centre[0]) + half[0] >= kIrLimit ||
        std::abs(centre[1]) + half[1] >= kIrLimit) {
      out.uncertain = true;
      return out;
    }
    out.left = out.top = std::numeric_limits<double>::max();
    out.right = out.bottom = std::numeric_limits<double>::lowest();
    for (const double depth : {nearest, centre[2] + half[2]}) {
      for (const double sign : {-1.0, 1.0}) {
        const double x = offsetX_ + h_ * (centre[0] + sign * half[0]) / depth;
        const double y = offsetY_ + h_ * (centre[1] + sign * half[1]) / depth;
        out.left = std::min(out.left, x - kSlack);
        out.right = std::max(out.right, x + kSlack);
        out.top = std::min(out.top, y - kSlack);
        out.bottom = std::max(out.bottom, y + kSlack);
      }
    }
    return out;
  }

private:
  static constexpr double kFixed = 65536.0;
  static constexpr double kIrLimit = 0x7FFF;
  static constexpr double kSlack = 2.0;

  lucent::rotation::Matrix3 rotation_{};
  std::array<double, 3> translation_{};
  std::array<double, 3> rowReach_{};
  double offsetX_ = 0.0;
  double offsetY_ = 0.0;
  double h_ = 0.0;
};

// How far the mode can move a vertex on each axis before it projects it; negative when it cannot be bounded.
double vertexReach(Pass &pass, const Mode &mode, std::uint32_t word) {
  if (mode.moves == Moves::Any) {
    return -1.0;
  }
  if (mode.moves == Moves::None || (word & kBit18) == 0u) {
    return 0.0;
  }
  if (mode.moves == Moves::Waved) {
    return kWaveReach;
  }
  // The sine sample, a halfword, is shifted up 16 and down by the scale; below 16 it reaches into y unbounded.
  const std::uint32_t scale = pass.scratchWord(scratch::kSwayScale) & 31u;
  return scale < kHalfBits ? -1.0 : std::ldexp(1.0, static_cast<int>(kWordBits - 1u - scale)) + 1.0;
}

// Where a vertex's spread lies against the retail screen and the canvas's columns (world_screen.h), as bits.
enum Place : std::uint8_t {
  kMayLeft = 1u << 0,         // may be left of the first retail column
  kMayRight = 1u << 1,        // may be right of the last
  kPastCanvasLeft = 1u << 2,  // left of the canvas's first column
  kPastCanvasRight = 1u << 3, // right of its last
  kAbove = 1u << 4,           // above the first row
  kBelow = 1u << 5,           // below the last
  kBehind = 1u << 6,
  kUncertain = 1u << 7,
};

// A vertex up to `inside` columns inside a retail column edge counts as past it.
std::uint8_t placeOf(const Spread &spread, psx::present::CullWindow canvas, double inside) {
  if (spread.behind) {
    return kBehind;
  }
  if (spread.uncertain) {
    return kUncertain;
  }
  std::uint8_t place = 0;
  place |= spread.left < inside ? kMayLeft : 0u;
  place |= spread.right >= kScreenColumns - inside ? kMayRight : 0u;
  place |= spread.right < canvas.left ? kPastCanvasLeft : 0u;
  place |= spread.left >= canvas.right ? kPastCanvasRight : 0u;
  place |= spread.bottom < 0.0 ? kAbove : 0u;
  place |= spread.top >= kScreenRows ? kBelow : 0u;
  return place;
}

// The current world's vertices, each placed once a pass.
class VertexSides {
public:
  VertexSides(Pass &pass, const Mode &mode, const Perspective &perspective, std::uint32_t vertices, double inside)
      : pass_(pass), mode_(mode), perspective_(perspective), canvas_(pass.columns()), inside_(inside),
        places_(vertices), done_(vertices, false) {}

  [[nodiscard]] bool holds(std::uint32_t index) const {
    return index < places_.size();
  }
  std::uint8_t at(std::uint32_t index) {
    if (!done_[index]) {
      const Vertex vertex = vertexAt(pass_, index);
      const double reach = vertexReach(pass_, mode_, vertex.word);
      places_[index] =
          reach < 0.0 ? kUncertain : placeOf(perspective_.spread(vertex.xy, vertex.z, reach), canvas_, inside_);
      done_[index] = true;
    }
    return places_[index];
  }

private:
  Pass &pass_;
  const Mode &mode_;
  const Perspective &perspective_;
  psx::present::CullWindow canvas_;
  double inside_;
  std::vector<std::uint8_t> places_;
  std::vector<bool> done_;
};

// Whether the current record may reach a margin: some corner past a retail column edge, not every corner past one
// canvas edge or row edge, and none behind the eye.
bool mayReachMargin(Pass &pass, VertexSides &sides) {
  std::array<std::uint32_t, 4> indices{};
  const int corners = cornerIndices(pass.current, indices);
  // An odd count of records ends in one of padding, which names vertices the world lacks and no list names.
  if (!std::all_of(indices.begin(), indices.begin() + corners, [&](std::uint32_t index) {
        return sides.holds(index);
      })) {
    return false;
  }
  std::uint8_t every = 0xFFu;
  std::uint8_t some = 0u;
  for (int corner = 0; corner < corners; ++corner) {
    const std::uint8_t place = sides.at(indices[corner]);
    every &= place;
    some |= place;
  }
  if ((some & kBehind) != 0u) {
    return false;
  }
  if ((some & kUncertain) != 0u) {
    return true;
  }
  return (some & (kMayLeft | kMayRight)) != 0u &&
         (every & (kPastCanvasLeft | kPastCanvasRight | kAbove | kBelow)) == 0u;
}

// The left-out polygons of one world that go on from its listed ones past an edge of the 4:3 picture: wholly past it,
// or all but a few columns of them, and joined by their corners, one to the next, to a listed one.
class Continuations {
public:
  explicit Continuations(std::uint32_t vertices) : groups_(vertices), listed_(vertices, false) {
    std::iota(groups_.begin(), groups_.end(), 0u);
  }

  void addListed(std::span<const std::uint32_t> corners) {
    for (const std::uint32_t corner : corners) {
      if (corner < listed_.size()) {
        listed_[corner] = true;
      }
    }
  }
  void addPast(std::span<const std::uint32_t> corners) {
    for (const std::uint32_t corner : corners) {
      groups_[groupOf(corner)] = groupOf(corners.front());
    }
  }
  // Once all are added.
  void settle() {
    goesOn_.assign(groups_.size(), false);
    for (std::uint32_t vertex = 0; vertex < groups_.size(); ++vertex) {
      if (listed_[vertex]) {
        goesOn_[groupOf(vertex)] = true;
      }
    }
  }
  [[nodiscard]] bool holds(std::uint32_t corner) {
    return goesOn_[groupOf(corner)];
  }

private:
  std::uint32_t groupOf(std::uint32_t vertex) {
    while (groups_[vertex] != vertex) {
      groups_[vertex] = groups_[groups_[vertex]];
      vertex = groups_[vertex];
    }
    return vertex;
  }

  std::vector<std::uint32_t> groups_;
  std::vector<bool> listed_;
  std::vector<bool> goesOn_;
};

// The current record's corners when it lies wholly past one side of the 4:3 picture and may reach the margin.
std::span<const std::uint32_t> cornersPast(Pass &pass, VertexSides &sides, std::array<std::uint32_t, 4> &indices) {
  if (!mayReachMargin(pass, sides)) {
    return {};
  }
  const std::span<const std::uint32_t> corners(indices.data(),
                                               static_cast<std::size_t>(cornerIndices(pass.current, indices)));
  std::uint8_t every = 0xFFu;
  for (const std::uint32_t corner : corners) {
    every &= sides.at(corner);
  }
  return (every & (kMayLeft | kMayRight)) != 0u ? corners : std::span<const std::uint32_t>{};
}

// A world's header, 0 while its page is not loaded: its record then holds nothing yet or the addresses it last had.
std::uint32_t loadedHeader(Core &core, std::uint32_t record) {
  const std::uint32_t reference = core.mem_r32(record + kRecordReference);
  if (reference == 0u || (reference & 1u) != 0u) {
    return 0u;
  }
  const std::uint32_t entry = core.mem_r32(reference);
  if (entry == 0u || (entry & 1u) != 0u) {
    return 0u;
  }
  const std::uint32_t header = core.mem_r32(record + kRecordHeader);
  return core.mem_r32(entry + kEntryFirstItem) == header ? header : 0u;
}

// Whether the camera is in a bonus stage or side path of a level mirrored there.
bool onMirroredPath(Core &c, const Title &title) {
  return isLevelIn(c, title.levelId, title.mirroredPaths) && onSidePath(c, title);
}

} // namespace

void drawMargins(Pass &pass, const Mode &mode, std::uint32_t list, std::uint32_t first) {
  Core &c = pass.core();
  const Title &title = pass.title();
  const std::uint32_t end = pass.next;
  const std::uint32_t zone = c.mem_r32(title.currentZone);
  const std::uint32_t records = c.mem_r32(zone + kZoneWorlds);
  const bool listedOnly = title.levelId != 0u && isLevelIn(c, title.levelId, title.listedOnly);
  const bool room = std::ranges::find(title.rooms, c.mem_r32(zone + kZoneId)) != title.rooms.end();
  const std::uint32_t worlds = c.mem_r32(records);
  if (worlds > kMaxWorlds) {
    warnOnce(kChannel.name(),
             "{}: the zone's records at 0x{:08X} hold {} worlds, past the scratchpad's {}: no margins",
             title.owner,
             records,
             worlds,
             kMaxWorlds);
    return;
  }
  std::array<Listed, kMaxWorlds> listed;
  std::array<std::uint32_t, kMaxWorlds> headers{};
  for (std::uint32_t world = 0; world < worlds; ++world) {
    const std::uint32_t header = loadedHeader(c, records + kFirstRecord + world * kRecordBytes);
    headers[world] = header;
    if (header == 0u) {
      continue;
    }
    listed[world].triangles.assign(std::min(c.mem_r32(header + kHeaderTriangles), kEntryIndices), 0u);
    listed[world].quads.assign(std::min(c.mem_r32(header + kHeaderQuads), kEntryIndices), 0u);
  }
  const auto count = static_cast<std::uint32_t>(pass.signedHalf(list));
  for (std::uint32_t i = 0; i < count; ++i) {
    const std::uint32_t entry = c.mem_r16(list + kListFirst + i * 2u);
    const std::uint32_t world = entry >> kEntryWorldShift;
    const std::uint32_t index = entry & (kEntryIndices - 1u);
    const std::uint32_t kind = entry & kKindMask;
    if (world >= worlds) {
      warnOnce(kChannel.name(), "{}: list entry 0x{:04X} names a world past the zone's {}", title.owner, entry, worlds);
      continue;
    }
    if (headers[world] == 0u) {
      continue;
    }
    std::vector<std::uint8_t> &table = kind == kKindTriangle ? listed[world].triangles : listed[world].quads;
    if (index >= table.size()) {
      warnOnce(kChannel.name(), "{}: list entry 0x{:04X} is past its world's {}", title.owner, entry, table.size());
      continue;
    }
    table[index] |= kind == kKindTriangle    ? kQuadWhole
                    : kind == kKindQuadFirst ? kQuadFirst
                    : kind == kKindQuadLast  ? kQuadLast
                                             : kQuadWhole;
  }

  // The modes store into the scratchpad, the GTE and the primitive buffer past its tail, and the linked worlds take the
  // scratchpad's spare blocks; all of it goes back.
  std::optional<psx::present::GuestRedraw> redraw;
  std::uint32_t drawn = worlds;
  if (const std::vector<LinkedWorld> linked = linkedWorlds(pass, records); !linked.empty()) {
    redraw.emplace(c);
    for (const LinkedWorld &world : linked) {
      headers[drawn] = world.header;
      listed[drawn].triangles.assign(std::min(c.mem_r32(world.header + kHeaderTriangles), kEntryIndices), 0u);
      listed[drawn].quads.assign(std::min(c.mem_r32(world.header + kHeaderQuads), kEntryIndices), 0u);
      for (std::uint32_t word = 0; word < world.block.size(); ++word) {
        pass.storeScratch(scratch::kWorlds + drawn * kWorldBlockBytes + word * 4u, world.block[word]);
      }
      ++drawn;
    }
  }

  // The left-out polygons that may reach a margin, and the backdrops' blocks.
  std::vector<std::uint32_t> backdrops;
  std::vector<std::uint32_t> kept;
  const Perspective perspective(pass.gte());
  for (std::uint32_t world = 0; world < drawn; ++world) {
    const std::uint32_t bits = world << kEntryWorldShift;
    const Listed &names = listed[world];
    pass.current.world = scratch::kBase + scratch::kWorlds + world * kWorldBlockBytes;
    pass.enterWorld();
    const std::uint32_t header = headers[world];
    const bool backdrop = header != 0u && c.mem_r32(header + kHeaderBackdrop) != 0u;
    if (header == 0u || (backdrop && (room || listedOnly))) {
      continue;
    }
    if (backdrop) {
      backdrops.push_back(pass.current.world);
    }
    const std::uint32_t vertices = c.mem_r32(header + kHeaderVertices);
    // What goes on from a listed polygon may start a little inside the edge.
    constexpr double kStartsInside = 16.0;
    VertexSides sides(pass, mode, perspective, vertices, listedOnly ? kStartsInside : 0.0);
    if (!listedOnly) {
      eachLeftOut(names, bits, [&](std::uint32_t entry) {
        pass.read(entry, pass.current);
        if (mayReachMargin(pass, sides)) {
          kept.push_back(entry);
        }
      });
      continue;
    }
    Continuations on(vertices);
    std::array<std::uint32_t, 4> corners{};
    eachListed(names, bits, [&](std::uint32_t entry) {
      pass.read(entry, pass.current);
      on.addListed(std::span(corners.data(), static_cast<std::size_t>(cornerIndices(pass.current, corners))));
    });
    eachLeftOut(names, bits, [&](std::uint32_t entry) {
      pass.read(entry, pass.current);
      if (const auto past = cornersPast(pass, sides, corners); !past.empty()) {
        on.addPast(past);
      }
    });
    on.settle();
    eachLeftOut(names, bits, [&](std::uint32_t entry) {
      pass.read(entry, pass.current);
      if (const auto past = cornersPast(pass, sides, corners); !past.empty() && on.holds(past.front())) {
        kept.push_back(entry);
      }
    });
  }

  std::vector<MarginPacket> packets;
  if (!kept.empty()) {
    if (!redraw) {
      redraw.emplace(c);
    }
    pass.captureInto(&packets);
    // The projectors decode the next entry as they go; any listed one serves.
    const std::uint32_t upcoming = list + kListFirst;
    for (const std::uint32_t entry : kept) {
      pass.decode(entry, pass.current);
      pass.enterWorld();
      pass.colours = pass.word(pass.current.world + block::kColours);
      loadPolygon(pass, mode, upcoming);
      pass.endPolygon();
    }
    pass.captureInto(nullptr);
  }
  redraw.reset();

  lucent::debug(
      kChannel, "{}: {} listed, {} through the mode, {} drawn", title.owner, count, kept.size(), packets.size());
  const bool mirrored =
      title.levelId != 0u && (isLevelIn(c, title.levelId, title.mirrored) || onMirroredPath(c, title));
  if (mirrored) {
    mirrorEdges(
        c,
        {.root = pass.ot, .first = first, .end = end, .retail = {.right = kScreenColumns}, .canvas = pass.columns()});
  }
  if (mirrored) {
    // The mirror image stands behind the level, not a backdrop the list leaves out whole: 4:3 never shows it here.
    std::erase_if(packets, [&](const MarginPacket &packet) {
      return pass.nearestLinked(packet.world) == 0u && std::ranges::find(backdrops, packet.world) != backdrops.end();
    });
  }
  if (listedOnly) {
    // Glows end where the list stops them: more of one would start at the 4:3 edge in a straight line.
    constexpr std::uint32_t kBlended = 0x02000000u;
    std::erase_if(packets, [](const MarginPacket &packet) {
      return (packet.words[0] & kBlended) != 0u;
    });
  }
  std::uint32_t pastBackdrops = 0u;
  for (const std::uint32_t world : backdrops) {
    if (const std::uint32_t nearest = pass.nearestLinked(world); nearest != 0u) {
      pastBackdrops = std::max(pastBackdrops, (nearest - pass.ot) / 4u + 1u);
    }
  }
  ListedCover cover(c,
                    {.orderingTable = pass.ot,
                     .slots = kTableSlots,
                     .pastBackdrops = pastBackdrops,
                     .first = first,
                     .end = end,
                     .columns = {.right = kScreenColumns},
                     .bottom = static_cast<int>(kScreenRows)});
  for (MarginPacket &packet : packets) {
    const std::uint32_t nearest = pass.nearestLinked(packet.world);
    if (nearest != 0u) {
      packet.slot = std::min(packet.slot, nearest);
    } else if (std::ranges::find(backdrops, packet.world) != backdrops.end()) {
      // A backdrop the list leaves out whole lies behind everything.
      packet.slot = pass.ot;
      continue;
    }
    packet.slot =
        pass.ot + 4u * cover.slotFor(std::span(packet.words.data(), packet.count), (packet.slot - pass.ot) / 4u);
  }
  // The table is walked from its first slot, the farthest; within a slot the farthest polygon first.
  std::stable_sort(packets.begin(), packets.end(), [](const MarginPacket &a, const MarginPacket &b) {
    return a.slot != b.slot ? a.slot < b.slot : a.depth > b.depth;
  });
  for (const MarginPacket &packet : packets) {
    c.hostPackets.insertBefore(c,
                               pass.ot,
                               linkOf(c.mem_r32(packet.slot)),
                               {.words = std::span(packet.words.data(), packet.count),
                                .places = std::span(packet.places.data(), packet.count),
                                .marginsOnly = true},
                               packet.site);
  }
}

void resetOrderingTable(Core &core, const Title &title) {
  core.hostPackets.discard(core.r[psx::cpu::kA0]);
  (void)completeOriginal(core, title.resetOt);
}

} // namespace crash::world
