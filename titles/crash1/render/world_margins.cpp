#include "crash1/render/world_margins.h"

#include "crash1/frame/frame_facts.h"
#include "crash1/render/draw_context.h"

#include "core.h"
#include "game.h"
#include "gte.h"
#include "gte_registers.h"
#include "emit_memory.h"
#include "guest_redraw.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/world_screen.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <lucent/log.h>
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
    0x80035438u, // Gte_RTransformWorlds
    0x80035898u, // ...Fog
    0x80035E10u, // ...Ripple
    0x80036340u, // ...Lightning
    0x80036BF4u, // ...Dark
    0x800375ECu, // ...Dark2
};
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
inline constexpr std::uint32_t kCameraZone = 0x80057914u;
inline constexpr std::uint32_t kZoneHeader = 0x10u;
inline constexpr std::uint32_t kWorldTable = 0x1F800100u;
inline constexpr std::uint32_t kWorldBytes = 0x40u;
inline constexpr std::uint32_t kMaxWorlds = 8u;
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

struct Candidate {
  std::uint32_t depth = 0;
  std::uint16_t entry = 0;
};

std::int16_t low(std::uint32_t word) {
  return static_cast<std::int16_t>(word & 0xFFFFu);
}
std::int16_t high(std::uint32_t word) {
  return static_cast<std::int16_t>(word >> 16);
}

// A vertex as the routine loads it: x and y in the second word, z from the first word's top byte and its low bits.
void loadVertex(Core &core, Gte &gte, std::uint32_t address, std::uint32_t xyReg, std::uint32_t zReg) {
  const std::uint32_t first = core.mem_r32(address);
  const std::uint32_t second = core.mem_r32(address + 4u);
  const std::uint32_t low = second & 0x70006u;
  gte.writeData(xyReg, second & 0xFFF8FFF8u);
  gte.writeData(zReg, ((first >> 24) << 3) | (low << 10) | (low >> 3));
}

// One retail call: its arguments, and the primitive buffer's tail and end after it.
struct Call {
  std::uint32_t entry = 0;
  std::uint32_t list = 0;
  std::uint32_t ot = 0;
  std::uint32_t slotBase = 0;
  std::uint32_t animFrame = 0;
  std::uint32_t tailWord = 0;
  std::uint32_t tail = 0;
  std::uint32_t end = 0;
};

// A margin packet, drawn just before `anchor`: the first node older than the batch in its slot.
struct Packet {
  std::uint32_t anchor = 0;
  std::array<std::uint32_t, kPacketBytes / 4u> words{};
  std::array<psx::gte::WordPlace, kPacketBytes / 4u> places{};
  std::uint32_t count = 0;
  std::uint32_t site = 0;
};

std::uint32_t linkOf(std::uint32_t tag) {
  return (tag & 0x00FFFFFFu) | 0x80000000u;
}

class Margins {
public:
  Margins(Core &core, psx::present::CullWindow canvas) : c_(core), canvas_(canvas) {}

  void draw(const Call &call);

private:
  void markListed(std::uint32_t list);
  void collect(std::uint32_t world, std::uint32_t slotBase);
  void drawBatch(std::span<const Candidate> batch, const Call &call);

  Core &c_;
  psx::present::CullWindow canvas_;
  std::array<std::bitset<kMaxPolygons>, kMaxWorlds> listed_{};
  std::vector<Candidate> candidates_;
  std::vector<Packet> packets_;
};

void Margins::markListed(std::uint32_t list) {
  const std::uint32_t count = c_.mem_r32(list);
  for (std::uint32_t i = 0; i < count; ++i) {
    const std::uint32_t entry = c_.mem_r16(list + kListEntries + i * 2u);
    const std::uint32_t world = entry >> kWorldShift;
    if (world < kMaxWorlds) {
      listed_[world].set(entry & kPolygonMask);
    }
  }
}

// The world's unlisted polygons that reach the canvas but not only the retail columns, projected as the routine
// projects them.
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
  for (std::uint32_t polygon = 0; polygon < count; ++polygon) {
    if (listed_[world].test(polygon)) {
      continue;
    }
    const std::uint32_t first = c_.mem_r32(polygons + polygon * 8u);
    const std::uint32_t second = c_.mem_r32(polygons + polygon * 8u + 4u);
    loadVertex(c_, gte, vertices + ((second >> 17) & 0x7FF8u), psx::gte::kVxy0, psx::gte::kVz0);
    loadVertex(c_, gte, vertices + ((second >> 5) & 0x7FF8u), psx::gte::kVxy1, psx::gte::kVz1);
    loadVertex(c_, gte, vertices + ((first >> 17) & 0x7FF8u), psx::gte::kVxy2, psx::gte::kVz2);
    gte.execute(psx::gte::kRtpt);
    if ((gte.readControl(psx::gte::kFlag) & kUnprojectable) != 0u) {
      continue;
    }
    const std::uint32_t depth =
        gte.readData(psx::gte::kSz1) + gte.readData(psx::gte::kSz2) + gte.readData(psx::gte::kSz3);
    // The routine's slot would wrap past the table's far end.
    if ((depth >> 5) >= slotBase) {
      continue;
    }
    std::int32_t left = INT32_MAX;
    std::int32_t right = INT32_MIN;
    std::int32_t top = INT32_MAX;
    std::int32_t bottom = INT32_MIN;
    for (std::uint32_t corner = 0; corner < 3u; ++corner) {
      const std::uint32_t xy = gte.projected(psx::gte::kSxy0 + corner).word();
      left = std::min<std::int32_t>(left, low(xy));
      right = std::max<std::int32_t>(right, low(xy));
      top = std::min<std::int32_t>(top, high(xy));
      bottom = std::max<std::int32_t>(bottom, high(xy));
    }
    const bool onCanvas = right >= canvas_.left - kHalfWidth && left < canvas_.right - kHalfWidth &&
                          bottom >= -kHalfHeight && top < kHalfHeight;
    const bool retailOnly = left >= -kHalfWidth && right < kHalfWidth;
    if (onCanvas && !retailOnly) {
      candidates_.push_back({depth, static_cast<std::uint16_t>((world << kWorldShift) | polygon)});
    }
  }
}

// One batch of candidates drawn by the routine with every store put back; the packets it linked are read out with
// the node each was linked before.
void Margins::drawBatch(std::span<const Candidate> batch, const Call &call) {
  const psx::present::EmitMemory mem(c_);
  {
    psx::present::GuestRedraw redraw(c_);
    const auto n = static_cast<std::uint32_t>(batch.size());
    const std::uint32_t list = (call.end - (kListEntries + n * 2u)) & ~3u;
    redraw.writeWord(list, n);
    // Walked from the last entry: the farthest is linked first.
    for (std::uint32_t i = 0; i < n; ++i) {
      redraw.writeHalf(list + kListEntries + i * 2u, batch[i].entry);
    }
    const std::array<std::uint32_t, 4> arguments{list, call.ot, call.slotBase, call.animFrame};
    if (!redraw.run(call.entry, arguments)) {
      return;
    }
    const std::uint32_t end = c_.mem_r32(call.tailWord);
    if (end > list) {
      lucent::error("crash1-world-margins", "a batch of {} margin polygons ran into its list", n);
      std::abort();
    }
    for (std::uint32_t slot = 0; slot < DrawContext::kOtEntries; ++slot) {
      const std::size_t slotStart = packets_.size();
      std::uint32_t node = linkOf(c_.mem_r32(call.ot + slot * 4u));
      while (node >= call.tail && node < end) {
        const std::uint32_t tag = c_.mem_r32(node);
        Packet packet;
        packet.count = tag >> 24;
        const auto words = std::span(packet.words.data(), packet.count);
        mem.readWords(node + 4u, words);
        mem.readPlaces(node + 4u, std::span(packet.places.data(), packet.count));
        packet.site = mem.placingSite(node + 4u, words);
        packets_.push_back(packet);
        node = linkOf(tag);
      }
      for (std::size_t i = slotStart; i < packets_.size(); ++i) {
        packets_[i].anchor = node;
      }
    }
  }
}

void Margins::draw(const Call &call) {
  const std::uint32_t header = c_.mem_r32(c_.mem_r32(kCameraZone) + kZoneHeader);
  const std::uint32_t worlds = c_.mem_r32(header);
  if (worlds > kMaxWorlds) {
    lucent::error("crash1-world-margins", "zone 0x{:08X} has {} worlds, past the scratchpad table's {}", header, worlds,
                  kMaxWorlds);
    std::abort();
  }
  {
    // The candidates are projected on the routine's GTE, which goes back with everything else.
    psx::present::GuestRedraw redraw(c_);
    markListed(call.list);
    for (std::uint32_t world = 0; world < worlds; ++world) {
      collect(world, call.slotBase);
    }
  }
  std::sort(candidates_.begin(), candidates_.end(), [](const Candidate &a, const Candidate &b) {
    return a.depth < b.depth;
  });
  // The packets and the batch's list share the room the retail world left in the primitive buffer.
  const std::uint32_t room = call.end - call.tail;
  const std::uint32_t perBatch = room > kListEntries + 4u ? (room - kListEntries - 4u) / (kPacketBytes + 2u) : 0u;
  if (perBatch == 0u) {
    return;
  }
  // Nearest first in each batch; the batches from the farthest down, so each slot's packets keep their order.
  const std::span<const Candidate> all(candidates_);
  for (std::size_t end = all.size(); end > 0;) {
    const std::size_t begin = end > perBatch ? end - perBatch : 0;
    drawBatch(all.subspan(begin, end - begin), call);
    end = begin;
  }
  for (const Packet &packet : packets_) {
    c_.hostPackets.insertBefore(c_,
                                call.ot,
                                packet.anchor,
                                {.words = std::span(packet.words.data(), packet.count),
                                 .places = std::span(packet.places.data(), packet.count)},
                                packet.site);
  }
}

template <std::uint32_t Entry> void transformWorlds(Core *core) {
  const psx::present::CullWindow canvas =
      psx::present::recordCanvasColumns(core->game->guestDisplay.plan(), crash::world::kScreenColumns);
  Call call{.entry = Entry, .list = core->r[kA0], .ot = core->r[kA1], .slotBase = core->r[kA2], .animFrame = core->r[kA3]};
  call.tailWord = core->mem_r32(core->r[kSp] + kTailWordArgument);
  if (!callOriginalOrPropagate(*core, Entry)) {
    return;
  }
  if (canvas.left == 0 && canvas.right == crash::world::kScreenColumns) {
    return;
  }
  const DrawContext context(*core);
  call.tail = core->mem_r32(call.tailWord);
  call.end = context.end();
  if (call.tailWord != context.tailWord() || call.ot != context.ot() || call.tail >= call.end) {
    lucent::error("crash1-world-margins", "world transform 0x{:08X} draws outside the current draw context", Entry);
    std::abort();
  }
  Margins(*core, canvas).draw(call);
}

// Gpu_RResetOT(ot, entries) rebuilds a table, and the margin packets inserted into it go with its links: Gpu_Update
// clears the table it just built without walking it while a load holds the swap (g_ns_load_done_flag).
void resetOrderingTable(Core *core) {
  core->hostPackets.discard(core->r[kA0]);
  callOriginalToReturn(*core, frame_facts::kGpuRResetOt, ExecutionBudget::currentTurn(*core), kOwner);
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
