#include "crash1/render/world_margins.h"

#include "crash1/entry/executable_symbols.h"
#include "crash1/entry/session.h"
#include "crash1/frame/frame_facts.h"
#include "crash1/frame/listed_polygons.h"
#include "crash1/render/beach_dunes.h"
#include "crash1/render/draw_context.h"
#include "crash1/render/near_clip.h"
#include "crash1/render/sky_mirror.h"
#include "crash1/render/vertex_views.h"
#include "crash1/render/world_sheet.h"
#include "render/edge_mirror.h"
#include "render/listed_cover.h"

#include "core.h"
#include "emit_memory.h"
#include "game.h"
#include "gte.h"
#include "gte_registers.h"
#include "guest_redraw.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/world_screen.h"
#include "runtime/guest_calls.h"
#include "runtime/warn_once.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <lucent/log.h>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace crash1 {
namespace {

using namespace psx::cpu;

inline constexpr std::string_view kOwner = "Crash 1 world margins";

// Gte_RTransformWorlds and its variants (list, ot, slotBase, animFrame; primsTailWord, texinfo, ...), each called by
// its own world drawer: walk the list from its last entry to its first, each entry a world in the top 4 bits and a
// polygon in the low 12.
inline constexpr std::array<std::uint32_t, 6> kEntries{
    exe::Gte_RTransformWorlds,
    exe::Gte_RTransformWorldsFog,
    exe::Gte_RTransformWorldsRipple,
    exe::Gte_RTransformWorldsLightning,
    exe::Gte_RTransformWorldsDark,
    exe::Gte_RTransformWorldsDark2,
};
// The levels whose worlds end inside the wide picture, with nothing or a hard-edged clear colour past them.
inline constexpr std::array<std::uint32_t, 17> kMirrored{0x06u,
                                                         0x07u,
                                                         0x08u,
                                                         0x0Cu,
                                                         0x0Du,
                                                         0x11u,
                                                         0x12u,
                                                         0x13u,
                                                         0x18u,
                                                         0x1Au,
                                                         0x1Eu,
                                                         0x20u,
                                                         0x22u,
                                                         0x23u,
                                                         0x2Du,
                                                         0x37u,
                                                         0x39u};
// The mirrored level whose list names the sky though walls hide it: there the mirror image lies in front of the sky.
inline constexpr std::uint32_t kMirroredOverSky = 0x1Au;
inline constexpr std::uint32_t kListEntries = 4u;
inline constexpr std::uint32_t kWorldShift = 12u;
inline constexpr std::uint32_t kPolygonMask = 0xFFFu;
inline constexpr std::uint32_t kMaxPolygons = kPolygonMask + 1u;
// The largest packet it builds (GT3, tag included).
inline constexpr std::uint32_t kPacketBytes = 0x28u;
// The fifth argument: the word holding the primitive buffer's tail.
inline constexpr std::uint32_t kTailWordArgument = 0x10u;

// The caller copies the camera zone's world table (zone header + 4) to the scratchpad: 0x40 bytes a world, 0x100
// halfwords (RMemcpy 0x80033FBC counts halfwords), the zone's 8 worlds.
inline constexpr std::uint32_t kCameraZone = exe::g_pads;
inline constexpr std::uint32_t kZoneHeader = 0x10u;
inline constexpr std::uint32_t kWorldTable = 0x1F800100u;
inline constexpr std::uint32_t kWorldBytes = 0x40u;
inline constexpr std::uint32_t kMaxWorlds = 8u;
// Where the beach's zones keep its sky.
inline constexpr std::uint32_t kSkyWorld = 0u;
inline constexpr std::uint32_t kWorldTranslation = 0x04u;
inline constexpr std::uint32_t kWorldHeader = 0x10u;
inline constexpr std::uint32_t kWorldPolygons = 0x14u;
inline constexpr std::uint32_t kWorldVertices = 0x18u;
// WGEO header word 0x0C: the polygon count (the polygon item's size over 8).
inline constexpr std::uint32_t kHeaderPolygonCount = 0x0Cu;

// Screen coordinates are centred (the draw offset adds the centre): 512 columns and 240 rows about 0.
inline constexpr std::int32_t kHalfWidth = crash::world::kScreenColumns / 2;
inline constexpr std::int32_t kHalfHeight = 120;
// RTPT FLAG: SZ3/OTZ saturated (a corner behind the eye) or divide overflow (a corner nearer than H / 2).
inline constexpr std::uint32_t kUnprojectable = (1u << 18) | (1u << 17);

// The table's slot for a polygon nearer than the list's base; a farther one wraps, and is linked at the farthest.
inline constexpr std::uint32_t kSlotMask = DrawContext::kOtEntries - 1u;
inline constexpr std::uint32_t kDepthShift = 5u;
inline constexpr std::uint16_t kNoSlot = 0xFFFFu;

// A margin polygon and the slot it is linked at.
struct Candidate {
  std::uint32_t depth = 0;
  std::uint32_t slot = 0;
  std::uint16_t entry = 0;
  // Its place in Margins::nearTriangles_, for one with a corner beside or behind the camera.
  std::optional<std::uint32_t> nearTriangle{};
};

std::int16_t low(std::uint32_t word) {
  return static_cast<std::int16_t>(word & 0xFFFFu);
}
std::int16_t high(std::uint32_t word) {
  return static_cast<std::int16_t>(word >> 16);
}

struct VertexRegisters {
  std::uint32_t xy = 0;
  std::uint32_t z = 0;
};

// A vertex as the routine loads it: x and y in the second word, z from the first word's top byte and its low bits.
void loadVertex(Core &core, std::uint32_t address, Gte &gte, const VertexRegisters &to) {
  const WorldVertex vertex{.first = core.mem_r32(address), .second = core.mem_r32(address + 4u)};
  gte.writeData(to.xy, vertex.second & 0xFFF8FFF8u);
  gte.writeData(to.z, vertex.zWord());
}

// A polygon's three corners, as the routine loads them.
void loadPolygon(Core &core, std::uint32_t polygon, Gte &gte, std::uint32_t vertices) {
  const std::uint32_t first = core.mem_r32(polygon);
  const std::uint32_t second = core.mem_r32(polygon + 4u);
  loadVertex(core, vertices + ((second >> 17) & 0x7FF8u), gte, {.xy = psx::gte::kVxy0, .z = psx::gte::kVz0});
  loadVertex(core, vertices + ((second >> 5) & 0x7FF8u), gte, {.xy = psx::gte::kVxy1, .z = psx::gte::kVz1});
  loadVertex(core, vertices + ((first >> 17) & 0x7FF8u), gte, {.xy = psx::gte::kVxy2, .z = psx::gte::kVz2});
}

std::uint32_t depthSum(Gte &gte) {
  return gte.readData(psx::gte::kSz1) + gte.readData(psx::gte::kSz2) + gte.readData(psx::gte::kSz3);
}

// One retail call: its arguments, and the primitive buffer's tail and end after it.
struct Call {
  std::uint32_t entry = 0;
  std::uint32_t list = 0;
  std::uint32_t ot = 0;
  std::uint32_t slotBase = 0;
  std::uint32_t animFrame = 0;
  std::uint32_t tailWord = 0;
  // Where the routine's packets begin, and the tail they end at.
  std::uint32_t first = 0;
  std::uint32_t tail = 0;
  std::uint32_t end = 0;
};

// A margin packet, drawn before the retail packets of its slot.
struct Packet {
  std::uint32_t slot = 0;
  std::uint32_t site = 0;
  TrianglePacket triangle;
};

// The worlds of the camera's zone.
std::uint32_t zoneWorlds(Core &core) {
  return core.mem_r32(core.mem_r32(core.mem_r32(kCameraZone) + kZoneHeader));
}

std::uint32_t linkOf(std::uint32_t tag) {
  return (tag & 0x00FFFFFFu) | 0x80000000u;
}

class Margins {
public:
  // `mirrored`: the edges' mirror image lies behind the margins.
  Margins(Core &core, psx::present::CullWindow canvas, bool mirrored)
      : c_(core), canvas_(canvas), mirrored_(mirrored), views_({.left = canvas.left - kHalfWidth,
                                                                .right = canvas.right - kHalfWidth,
                                                                .retail = kHalfWidth,
                                                                .rows = kHalfHeight}),
        listedSlots_(std::size_t{kMaxWorlds} * kMaxPolygons, kNoSlot) {}

  void draw(const Call &call);
  // The edges' mirror image drawn right in front of the sky instead of behind everything.
  void mirrorOverSky(const crash::EdgeMirror &mirror) {
    overSky_ = mirror;
  }

private:
  void collect(std::uint32_t world, std::uint32_t slotBase);
  void placeAsListed(const Call &call);
  void drawBatch(std::span<const Candidate> batch, const Call &call);
  // The routine over a batch's list at `list`, its packets read out in the order it built them.
  void
  runBatch(psx::present::GuestRedraw &redraw, std::uint32_t list, std::span<const Candidate> batch, const Call &call);
  void drawSkies(std::uint32_t worlds, const Call &call);
  void drawDunes(std::uint32_t worlds, const Call &call);
  void drawSheet(std::uint32_t world, const WorldSheet &sheet, std::uint32_t slot, const Call &call);
  [[nodiscard]] bool crossesMargin(Gte &gte) const;
  void insertPackets(const Call &call);

  Core &c_;
  psx::present::CullWindow canvas_;
  bool mirrored_;
  VertexViews views_;
  std::optional<crash::EdgeMirror> overSky_;
  // Each listed polygon's own slot, by world and polygon.
  std::vector<std::uint16_t> listedSlots_;
  std::vector<Candidate> candidates_;
  std::vector<Packet> packets_;
  std::vector<ViewTriangle> nearTriangles_;
  Lens lens_{};
  // The nearest slot each world's listed polygons are linked at.
  std::array<std::uint32_t, kMaxWorlds> nearest_{};
  // The worlds the list names a polygon of.
  std::array<bool, kMaxWorlds> listed_{};
};

// Whether the triangle just projected reaches the canvas but not only its retail columns.
bool Margins::crossesMargin(Gte &gte) const {
  std::int32_t left = INT32_MAX;
  std::int32_t right = INT32_MIN;
  std::int32_t top = INT32_MAX;
  std::int32_t bottom = INT32_MIN;
  for (std::uint32_t corner = 0; corner < 3u; ++corner) {
    const std::uint32_t xy = gte.projected(corner).word();
    left = std::min<std::int32_t>(left, low(xy));
    right = std::max<std::int32_t>(right, low(xy));
    top = std::min<std::int32_t>(top, high(xy));
    bottom = std::max<std::int32_t>(bottom, high(xy));
  }
  const bool onCanvas = right >= canvas_.left - kHalfWidth && left < canvas_.right - kHalfWidth &&
                        bottom >= -kHalfHeight && top < kHalfHeight;
  const bool retailOnly = left >= -kHalfWidth && right < kHalfWidth;
  return onCanvas && !retailOnly;
}

// The world's polygons at the routine's depths: a listed one keeps its own slot; an unlisted one that reaches the
// canvas but not only the retail columns is a candidate, decided on the routine's GTE unless its corners rule it out.
void Margins::collect(std::uint32_t world, std::uint32_t slotBase) {
  const std::uint32_t table = kWorldTable + world * kWorldBytes;
  const std::uint32_t polygons = c_.mem_r32(table + kWorldPolygons);
  const std::uint32_t vertices = c_.mem_r32(table + kWorldVertices);
  const std::uint32_t count = c_.mem_r32(c_.mem_r32(table + kWorldHeader) + kHeaderPolygonCount);
  if (count > kMaxPolygons) {
    lucent::error("crash1-world-margins", "world {} holds {} polygons, past the list's 12-bit index", world, count);
    return;
  }
  Gte &gte = c_.gte();
  for (std::uint32_t axis = 0; axis < psx::gte::kTranslationWords; ++axis) {
    gte.writeControl(psx::gte::kTranslationX + axis, c_.mem_r32(table + kWorldTranslation + axis * 4u));
  }
  std::uint16_t *const listed = &listedSlots_[std::size_t{world} * kMaxPolygons];
  views_.open(gte, vertices);
  for (std::uint32_t polygon = 0; polygon < count; ++polygon) {
    const std::array<const VertexView *, 3> corners = views_.polygon(c_, polygons + polygon * 8u);
    const std::uint32_t depth = corners[0]->depth + corners[1]->depth + corners[2]->depth;
    if (listed[polygon] != kNoSlot) {
      listed[polygon] = static_cast<std::uint16_t>((slotBase - (depth >> kDepthShift)) & kSlotMask);
      continue;
    }
    if ((corners[0]->edges() & corners[1]->edges() & corners[2]->edges()) != 0u) {
      continue;
    }
    loadPolygon(c_, polygons + polygon * 8u, gte, vertices);
    gte.execute(psx::gte::kRtpt);
    const std::uint32_t step = depth >> kDepthShift;
    Candidate candidate{.depth = depth,
                        .slot = step < slotBase ? slotBase - step : 0u,
                        .entry = static_cast<std::uint16_t>((world << kWorldShift) | polygon)};
    if ((gte.readControl(psx::gte::kFlag) & kUnprojectable) != 0u) {
      const ViewTriangle triangle = viewTriangle(gte);
      if (!reachesMargin(triangle,
                         lens_,
                         static_cast<float>(canvas_.left - kHalfWidth),
                         static_cast<float>(canvas_.right - kHalfWidth),
                         static_cast<float>(kHalfWidth))) {
        continue;
      }
      candidate.nearTriangle = static_cast<std::uint32_t>(nearTriangles_.size());
      nearTriangles_.push_back(triangle);
    } else if (!crossesMargin(gte)) {
      continue;
    }
    candidates_.push_back(candidate);
  }
}

// The routine's walk over the sort list links each polygon at the nearer of its own slot and the walk's farthest so
// far (0x800357E8): the list's order, not depth alone, decides. A world the list puts first, as the sky, ends at the
// farthest slot whatever its depth. A candidate is linked no nearer than its world's listed polygons end,
// and one of a sky the list leaves out whole at the farthest slot. Where the edges are mirrored such a sky stays out:
// the 4:3 picture is indoors, and the walls' mirror image goes on.
void Margins::placeAsListed(const Call &call) {
  const std::uint32_t count = c_.mem_r32(call.list);
  std::uint32_t walk = kSlotMask;
  for (std::uint32_t i = count; i-- > 0;) {
    const std::uint32_t entry = c_.mem_r16(call.list + kListEntries + i * 2u);
    const std::uint32_t world = entry >> kWorldShift;
    if (world >= kMaxWorlds) {
      continue;
    }
    walk = std::min<std::uint32_t>(walk, listedSlots_[world * kMaxPolygons + (entry & kPolygonMask)]);
    nearest_[world] = std::max(nearest_[world], walk);
    listed_[world] = true;
  }
  for (Candidate &candidate : candidates_) {
    const std::uint32_t world = candidate.entry >> kWorldShift;
    if (listed_[world]) {
      candidate.slot = std::min(candidate.slot, nearest_[world]);
    } else if (SkyMirror::isSky(c_, c_.mem_r32(kWorldTable + world * kWorldBytes + kWorldHeader))) {
      candidate.slot = 0u;
    }
  }
  if (mirrored_) {
    std::erase_if(candidates_, [this](const Candidate &candidate) {
      const std::uint32_t world = candidate.entry >> kWorldShift;
      return !listed_[world] && SkyMirror::isSky(c_, c_.mem_r32(kWorldTable + world * kWorldBytes + kWorldHeader));
    });
  }
}

// One batch drawn by the routine with every store put back; its packets are read out in the order it built them.
void Margins::drawBatch(std::span<const Candidate> batch, const Call &call) {
  psx::present::GuestRedraw redraw(c_);
  const auto n = static_cast<std::uint32_t>(batch.size());
  runBatch(redraw, (call.end - (kListEntries + n * 2u)) & ~3u, batch, call);
}

void Margins::runBatch(psx::present::GuestRedraw &redraw,
                       std::uint32_t list,
                       std::span<const Candidate> batch,
                       const Call &call) {
  const psx::present::EmitMemory mem(c_);
  const auto n = static_cast<std::uint32_t>(batch.size());
  redraw.writeWord(list, n);
  // Walked from the last entry, so the batch's first is built first.
  for (std::uint32_t i = 0; i < n; ++i) {
    redraw.writeHalf(list + kListEntries + (n - 1u - i) * 2u, batch[i].entry);
  }
  const std::array<std::uint32_t, 4> arguments{list, call.ot, call.slotBase, call.animFrame};
  if (!redraw.run(call.entry, arguments)) {
    return;
  }
  const std::uint32_t end = c_.mem_r32(call.tailWord);
  if (end > list) {
    crash::warnOnce("crash1-world-margins", "a batch of {} margin polygons ran into its list: left out", n);
    return;
  }
  std::uint32_t node = call.tail;
  for (const Candidate &candidate : batch) {
    Packet packet;
    packet.slot = candidate.slot;
    TrianglePacket &triangle = packet.triangle;
    triangle.count = c_.mem_r32(node) >> 24;
    if (triangle.count > triangle.words.size()) {
      crash::warnOnce("crash1-world-margins",
                      "a margin packet at 0x{:08X} holds {} words: the rest of its batch is left out",
                      node,
                      triangle.count);
      return;
    }
    const auto words = std::span(triangle.words.data(), triangle.count);
    mem.readWords(node + 4u, words);
    mem.readPlaces(node + 4u, std::span(triangle.places.data(), triangle.count));
    packet.site = mem.placingSite(node + 4u, words);
    node += 4u + triangle.count * 4u;
    if (!candidate.nearTriangle) {
      packets_.push_back(packet);
      continue;
    }
    std::vector<TrianglePacket> pieces;
    clipNear(triangle, nearTriangles_[*candidate.nearTriangle], lens_, pieces);
    for (const TrianglePacket &piece : pieces) {
      packets_.push_back({.slot = packet.slot, .site = packet.site, .triangle = piece});
    }
  }
  if (node != end) {
    crash::warnOnce("crash1-world-margins",
                    "a batch of {} margin polygons built 0x{:X} bytes, read 0x{:X}",
                    n,
                    end - call.tail,
                    node - call.tail);
  }
}

void Margins::draw(const Call &call) {
  const std::uint32_t header = c_.mem_r32(c_.mem_r32(kCameraZone) + kZoneHeader);
  const std::uint32_t worlds = c_.mem_r32(header);
  if (worlds > kMaxWorlds) {
    crash::warnOnce("crash1-world-margins",
                    "zone 0x{:08X} has {} worlds, past the scratchpad table's {}: no margins",
                    header,
                    worlds,
                    kMaxWorlds);
    return;
  }
  {
    // The polygons are projected on the routine's GTE, which goes back with everything else.
    psx::present::GuestRedraw redraw(c_);
    const std::uint32_t listed = c_.mem_r32(call.list);
    for (std::uint32_t i = 0; i < listed; ++i) {
      const std::uint32_t entry = c_.mem_r16(call.list + kListEntries + i * 2u);
      if ((entry >> kWorldShift) < kMaxWorlds) {
        listedSlots_[(entry >> kWorldShift) * kMaxPolygons + (entry & kPolygonMask)] = 0u;
      }
    }
    lens_ = lensOf(c_.gte());
    for (std::uint32_t world = 0; world < worlds; ++world) {
      collect(world, call.slotBase);
    }
  }
  placeAsListed(call);
  if (overSky_) {
    overSky_->from = call.ot + std::min(nearest_[kSkyWorld] + 1u, kSlotMask) * 4u;
    crash::mirrorEdges(c_, *overSky_);
  }
  drawSkies(worlds, call);
  drawDunes(worlds, call);
  // Farthest slot first, and the farthest first within a slot: each slot's packets are linked in drawing order.
  std::sort(candidates_.begin(), candidates_.end(), [](const Candidate &a, const Candidate &b) {
    return a.slot != b.slot ? a.slot < b.slot : a.depth > b.depth;
  });
  // The packets and the batch's list share the room the retail world left in the primitive buffer.
  const std::uint32_t room = call.end - call.tail;
  const std::uint32_t perBatch = room > kListEntries + 4u ? (room - kListEntries - 4u) / (kPacketBytes + 2u) : 0u;
  if (perBatch == 0u) {
    return;
  }
  const std::span<const Candidate> all(candidates_);
  for (std::size_t begin = 0; begin < all.size(); begin += perBatch) {
    drawBatch(all.subspan(begin, std::min<std::size_t>(perBatch, all.size() - begin)), call);
  }
  insertPackets(call);
}

// Each sky's mirror image at both sides, in the sky's own slot.
void Margins::drawSkies(std::uint32_t worlds, const Call &call) {
  for (std::uint32_t world = 0; world < worlds; ++world) {
    const std::uint32_t table = kWorldTable + world * kWorldBytes;
    const std::uint32_t header = c_.mem_r32(table + kWorldHeader);
    if (SkyMirror::isSky(c_, header) && (listed_[world] || !mirrored_)) {
      const SkyMirror mirror(c_,
                             {.header = header,
                              .polygons = c_.mem_r32(table + kWorldPolygons),
                              .vertices = c_.mem_r32(table + kWorldVertices)});
      drawSheet(world, mirror.sheet(), nearest_[world], call);
    }
  }
}

// The port's dunes beside the beach. They are linked before everything in the slot after the sky's last, and packets_
// holds them before the margins' own, so they cover only the sky.
void Margins::drawDunes(std::uint32_t worlds, const Call &call) {
  for (std::uint32_t world = 0; world < worlds; ++world) {
    if (beach_dunes::isBeach(c_, c_.mem_r32(kWorldTable + world * kWorldBytes + kWorldHeader))) {
      drawSheet(world, beach_dunes::sheet(), std::min(nearest_[kSkyWorld] + 1u, kSlotMask), call);
    }
  }
}

// The sheet through the world's own table entry, with its polygons and vertices swapped for the sheet's.
void Margins::drawSheet(std::uint32_t world, const WorldSheet &sheet, std::uint32_t slot, const Call &call) {
  const std::span<const WorldVertex> vertices = sheet.vertices;
  const std::span<const WorldPolygon> polygons = sheet.polygons;
  const std::uint32_t vertexAt = call.end - static_cast<std::uint32_t>(vertices.size_bytes());
  const std::uint32_t polygonAt = vertexAt - static_cast<std::uint32_t>(polygons.size_bytes());
  if (polygonAt < call.tail + kListEntries + 4u + kPacketBytes + 2u) {
    return;
  }
  const std::uint32_t table = kWorldTable + world * kWorldBytes;
  const auto writeSheet = [&](psx::present::GuestRedraw &redraw) {
    for (std::uint32_t i = 0; i < vertices.size(); ++i) {
      redraw.writeWord(vertexAt + i * 8u, vertices[i].first);
      redraw.writeWord(vertexAt + i * 8u + 4u, vertices[i].second);
    }
    for (std::uint32_t i = 0; i < polygons.size(); ++i) {
      redraw.writeWord(polygonAt + i * 8u, polygons[i].first);
      redraw.writeWord(polygonAt + i * 8u + 4u, polygons[i].second);
    }
    redraw.writeWord(table + kWorldPolygons, polygonAt);
    redraw.writeWord(table + kWorldVertices, vertexAt);
  };
  std::vector<Candidate> seen;
  {
    psx::present::GuestRedraw redraw(c_);
    writeSheet(redraw);
    Gte &gte = c_.gte();
    for (std::uint32_t axis = 0; axis < psx::gte::kTranslationWords; ++axis) {
      gte.writeControl(psx::gte::kTranslationX + axis, c_.mem_r32(table + kWorldTranslation + axis * 4u));
    }
    for (std::uint32_t polygon = 0; polygon < polygons.size(); ++polygon) {
      loadPolygon(c_, polygonAt + polygon * 8u, gte, vertexAt);
      gte.execute(psx::gte::kRtpt);
      if ((gte.readControl(psx::gte::kFlag) & kUnprojectable) == 0u && crossesMargin(gte)) {
        seen.push_back({depthSum(gte), slot, static_cast<std::uint16_t>((world << kWorldShift) | polygon)});
      }
    }
  }
  std::sort(seen.begin(), seen.end(), [](const Candidate &a, const Candidate &b) {
    return a.depth > b.depth;
  });
  const std::uint32_t perBatch = (polygonAt - call.tail - kListEntries - 4u) / (kPacketBytes + 2u);
  const std::span<const Candidate> all(seen);
  for (std::size_t begin = 0; begin < all.size(); begin += perBatch) {
    const std::span<const Candidate> batch = all.subspan(begin, std::min<std::size_t>(perBatch, all.size() - begin));
    psx::present::GuestRedraw redraw(c_);
    writeSheet(redraw);
    runBatch(redraw, (polygonAt - (kListEntries + static_cast<std::uint32_t>(batch.size()) * 2u)) & ~3u, batch, call);
  }
}

void Margins::insertPackets(const Call &call) {
  std::uint32_t pastSkies = 0u;
  for (std::uint32_t world = 0; world < kMaxWorlds; ++world) {
    if (listed_[world] && SkyMirror::isSky(c_, c_.mem_r32(kWorldTable + world * kWorldBytes + kWorldHeader))) {
      pastSkies = std::max(pastSkies, nearest_[world] + 1u);
    }
  }
  crash::ListedCover cover(c_,
                           {.orderingTable = call.ot,
                            .slots = DrawContext::kOtEntries,
                            .pastBackdrops = pastSkies,
                            .first = call.first,
                            .end = call.tail,
                            .columns = {.left = -kHalfWidth, .right = kHalfWidth},
                            .top = -kHalfHeight,
                            .bottom = kHalfHeight});
  for (const Packet &packet : packets_) {
    const auto words = std::span(packet.triangle.words.data(), packet.triangle.count);
    const std::uint32_t slot = cover.slotFor(words, packet.slot);
    c_.hostPackets.insertBefore(c_,
                                call.ot,
                                linkOf(c_.mem_r32(call.ot + slot * 4u)),
                                {.words = words,
                                 .places = std::span(packet.triangle.places.data(), packet.triangle.count),
                                 .marginsOnly = true},
                                packet.site);
  }
}

// The list this draw walks: a real one's own, kept for the in-betweens; a replay's, with what the tick before listed
// too, written at the end of the primitive buffer, whose stores go back with the replay.
std::uint32_t listToDraw(Core &core, std::uint32_t list) {
  DrawReplay &replay = session(core).drawReplay;
  if (!replay.frame().replaying()) {
    ListedPolygons::Worlds worlds{};
    const std::uint32_t count = zoneWorlds(core);
    for (std::uint32_t world = 0; world < std::min(count, kMaxWorlds); ++world) {
      worlds[world] = core.mem_r32(kWorldTable + world * kWorldBytes + kWorldHeader);
    }
    replay.listed().drew(core, list, worlds);
    return list;
  }
  const std::span<const std::uint16_t> both = replay.listed().both();
  const DrawContext context(core);
  const auto count = static_cast<std::uint32_t>(both.size());
  const std::uint32_t bytes = kListEntries + count * 2u;
  if (both.empty() || context.end() - context.tail() < count * kPacketBytes + bytes + 4u) {
    return list;
  }
  const std::uint32_t at = (context.end() - bytes) & ~3u;
  core.mem_w32(at, count);
  for (std::uint32_t i = 0; i < count; ++i) {
    core.mem_w16(at + kListEntries + i * 2u, both[i]);
  }
  return at;
}

template <std::uint32_t Entry> void transformWorlds(Core *core) {
  core->r[kA0] = listToDraw(*core, core->r[kA0]);
  const psx::present::CullWindow canvas =
      psx::present::recordCanvasColumns(core->game->guestDisplay.plan(), crash::world::kScreenColumns);
  Call call{
      .entry = Entry, .list = core->r[kA0], .ot = core->r[kA1], .slotBase = core->r[kA2], .animFrame = core->r[kA3]};
  call.tailWord = core->mem_r32(core->r[kSp] + kTailWordArgument);
  const std::uint32_t first = core->mem_r32(call.tailWord);
  if (!callOriginalOrPropagate(*core, Entry)) {
    return;
  }
  if (canvas.left == 0 && canvas.right == crash::world::kScreenColumns) {
    return;
  }
  const DrawContext context(*core);
  call.first = first;
  call.tail = core->mem_r32(call.tailWord);
  call.end = context.end();
  if (call.tailWord != context.tailWord() || call.ot != context.ot() || call.tail >= call.end) {
    crash::warnOnce(
        "crash1-world-margins", "world transform 0x{:08X} draws outside the current draw context: no margins", Entry);
    return;
  }
  const bool mirrored = crash::isLevelIn(*core, exe::gp_pbak_mode, kMirrored);
  const crash::EdgeMirror mirror{.root = call.ot,
                                 .first = first,
                                 .end = call.tail,
                                 .retail = {.left = -kHalfWidth, .right = kHalfWidth},
                                 .canvas = {.left = canvas.left - kHalfWidth, .right = canvas.right - kHalfWidth}};
  Margins margins(*core, canvas, mirrored);
  if (core->mem_r32(exe::gp_pbak_mode) == kMirroredOverSky) {
    margins.mirrorOverSky(mirror);
  } else if (mirrored) {
    crash::mirrorEdges(*core, mirror);
  }
  margins.draw(call);
}

// Gpu_RResetOT(ot, entries) rebuilds a table, and the margin packets inserted into it go with its links: Gpu_Update
// clears the table it just built without walking it while a load holds the swap (g_ns_load_done_flag).
void resetOrderingTable(Core *core) {
  core->hostPackets.discard(core->r[kA0]);
  (void)crash::completeOriginal(*core, frame_facts::kGpuRResetOt);
}

} // namespace

void WorldMargins::registerOverride(Core &core) {
  installNativeOverride(core, frame_facts::kGpuRResetOt, kOwner, resetOrderingTable);
  installNativeOverride(core, kEntries[0], kOwner, transformWorlds<kEntries[0]>, NativeReturn::Void);
  installNativeOverride(core, kEntries[1], kOwner, transformWorlds<kEntries[1]>, NativeReturn::Void);
  installNativeOverride(core, kEntries[2], kOwner, transformWorlds<kEntries[2]>, NativeReturn::Void);
  installNativeOverride(core, kEntries[3], kOwner, transformWorlds<kEntries[3]>, NativeReturn::Void);
  installNativeOverride(core, kEntries[4], kOwner, transformWorlds<kEntries[4]>, NativeReturn::Void);
  installNativeOverride(core, kEntries[5], kOwner, transformWorlds<kEntries[5]>, NativeReturn::Void);
}

} // namespace crash1
