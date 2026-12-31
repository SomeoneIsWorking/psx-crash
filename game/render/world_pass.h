// world_pass.h — the world renderer's polygon on its way through the scene's mode (Crash 2 Gfx_DrawWorlds
// 0x80041E5C, Crash 3 0x80040ED8; crash2-decomp docs/notes/world-renderer.md, crash3-decomp
// docs/notes/world-renderer.md). Every scratchpad word, primitive word and GTE register ends as the retail code leaves
// it; the guest clock is charged the instructions the title's retail path runs.
#pragma once

#include "core.h"
#include "emit_memory.h"
#include "gte.h"
#include "render/world_screen.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace crash::world {

// The instructions of a retail routine from its offset `first` to its offset `last`, both included.
constexpr std::uint32_t run([[maybe_unused]] std::uint32_t routine, std::uint32_t first, std::uint32_t last) {
  return (last - first) / 4u + 1u;
}

// SRA and the sign bit of a guest word.
constexpr std::uint32_t sra(std::uint32_t value, std::uint32_t shift) {
  return static_cast<std::uint32_t>(static_cast<std::int32_t>(value) >> (shift & 31u));
}
constexpr bool negative(std::uint32_t value) {
  return static_cast<std::int32_t>(value) < 0;
}

// Scratchpad words of the renderer, as offsets from its base (the same in both titles).
namespace scratch {
inline constexpr std::uint32_t kBase = 0x1F800000u;
inline constexpr std::uint32_t kSavedSp = 0x000u;
inline constexpr std::uint32_t kFogShift = 0x008u;
inline constexpr std::uint32_t kFogStart = 0x010u;
inline constexpr std::uint32_t kClock = 0x01Cu;
inline constexpr std::uint32_t kSwayScale = 0x060u;
inline constexpr std::uint32_t kDrawTriangle = 0x064u;
inline constexpr std::uint32_t kDrawQuad = 0x068u;
inline constexpr std::uint32_t kDrained = 0x06Cu;
inline constexpr std::uint32_t kLinkTail = 0x070u;
inline constexpr std::uint32_t kEntryWorld = 0x074u;
inline constexpr std::uint32_t kUpcoming = 0x078u;
inline constexpr std::uint32_t kLamp1Xy = 0x07Cu;
inline constexpr std::uint32_t kLamp1Z = 0x080u;
inline constexpr std::uint32_t kPulse = 0x084u;
inline constexpr std::uint32_t kLamp2Xy = 0x088u;
inline constexpr std::uint32_t kLamp2Z = 0x08Cu;
inline constexpr std::uint32_t kShade = 0x090u;
inline constexpr std::uint32_t kLightX = 0x094u;
inline constexpr std::uint32_t kLightZ = 0x098u;
inline constexpr std::uint32_t kFirst = 0x09Cu;
inline constexpr std::uint32_t kProjectTriangle = 0x0A8u;
inline constexpr std::uint32_t kProjectQuad = 0x0ACu;
inline constexpr std::uint32_t kLitWords = 0x0B0u;
inline constexpr std::uint32_t kCameraX = 0x0C0u;
inline constexpr std::uint32_t kCameraY = 0x0C4u;
// The camera's z, which the lit modes reuse for a corner's colour.
inline constexpr std::uint32_t kCameraZ = 0x0C8u;
inline constexpr std::uint32_t kPhase = 0x0CCu;
inline constexpr std::uint32_t kDepthShifts = 0x0D0u;
inline constexpr std::uint32_t kCornerColour = 0x0DCu;
inline constexpr std::uint32_t kSwayShift = 0x0F0u;
inline constexpr std::uint32_t kLightTexture = 0x0F4u;
inline constexpr std::uint32_t kWaves = 0x100u;
inline constexpr std::uint32_t kQuadFirstXy = 0x178u;
inline constexpr std::uint32_t kQuadFirstZ = 0x17Cu;
inline constexpr std::uint32_t kRotated = 0x184u;
inline constexpr std::uint32_t kLitDepth = 0x188u;
inline constexpr std::uint32_t kCornerShades = 0x190u;
inline constexpr std::uint32_t kModeColour = 0x1A8u;
inline constexpr std::uint32_t kQuadFirstVxy = 0x1B4u;
inline constexpr std::uint32_t kQuadFirstVz = 0x1B8u;
inline constexpr std::uint32_t kVertexMask = 0x1D8u;
inline constexpr std::uint32_t kPairMask = 0x1DCu;
inline constexpr std::uint32_t kLampFar = 0x1F0u;
inline constexpr std::uint32_t kTintFar = 0x1FCu;
inline constexpr std::uint32_t kLampFull = 0x208u;
inline constexpr std::uint32_t kTint = 0x214u;
inline constexpr std::uint32_t kScreenEnd = 0x21Cu;
inline constexpr std::uint32_t kLevelShift = 0x22Cu;
inline constexpr std::uint32_t kWorlds = 0x280u;
} // namespace scratch

// A world block in the scratchpad (WorldBlock): its offset and tables.
namespace block {
inline constexpr std::uint32_t kOffsetXy = 0x00u;
inline constexpr std::uint32_t kOffsetZ = 0x04u;
inline constexpr std::uint32_t kTriangles = 0x08u;
inline constexpr std::uint32_t kQuads = 0x0Cu;
inline constexpr std::uint32_t kVertices = 0x10u;
inline constexpr std::uint32_t kColours = 0x14u;
inline constexpr std::uint32_t kAnimations = 0x18u;
inline constexpr std::uint32_t kTextures = 0x1Cu;
} // namespace block

// A sort list entry's kind (bits 11 and 12).
inline constexpr std::uint32_t kKindMask = 0x1800u;
inline constexpr std::uint32_t kKindTriangle = 0x0000u;
inline constexpr std::uint32_t kKindQuadFirst = 0x0800u;
inline constexpr std::uint32_t kKindQuadLast = 0x1000u;
inline constexpr std::uint32_t kKindQuad = 0x1800u;

// The VXY mask of a vertex word and the pair mask that keeps x's carry out of y.
inline constexpr std::uint32_t kVertexMask = 0xFFF0FFF0u;
inline constexpr std::uint32_t kPairMask = 0xFFFEFFFFu;
// A vertex word's bits the modes read.
inline constexpr std::uint32_t kBit18 = 0x40000u;
inline constexpr std::uint32_t kBit19 = 0x80000u;
// The ordering table's deepest polygon slot.
inline constexpr std::uint32_t kDeepest = 0x770u;

// A decoded sort list entry: its world block (scratchpad address), kind and record words.
struct Record {
  std::uint32_t world = 0;
  std::uint32_t kind = 0;
  std::uint32_t first = 0;
  std::uint32_t second = 0;
};

// The scratchpad's world blocks (scratch::kWorlds), one per world of the zone, in the order of its world records.
inline constexpr std::uint32_t kWorldBlockBytes = 0x20u;
inline constexpr std::uint32_t kMaxWorlds = 8u;

// The largest primitive a drawer builds (GT4: tag and 12 words).
inline constexpr std::uint32_t kMaxPacketWords = 13u;

// A polygon the sort list leaves out, built by the scene's mode for the margins (world_margins.h): its words after the
// tag, their places, its world, depth and slot.
struct MarginPacket {
  std::uint32_t world = 0;
  std::uint32_t depth = 0;
  std::uint32_t slot = 0;
  std::uint32_t count = 0;
  std::uint32_t site = 0;
  std::array<std::uint32_t, kMaxPacketWords - 1u> words{};
  std::array<psx::gte::WordPlace, kMaxPacketWords - 1u> places{};
};

class Pass;
using Step = void (*)(Pass &);

// A scene mode: the setup and the four steps the scene stores, and the host steps standing for them. The setup runs
// as guest code.
// Which loaded corners a mode's projectors move before they project them.
enum class Moves : std::uint8_t {
  // None: the default projectors project the corners as loaded.
  None,
  // Vertices with bit 18 set, by the sway (sway, Crash 3's underwater): each axis by at most the sine table's
  // reach, 2^31 >> the scratchpad's sway scale (`sway`, world_modes.cpp).
  Swayed,
  // Vertices with bit 18 set, along y by the scratchpad's wave table: at most 255 (Crash 2's waves).
  Waved,
  // Not read for this (Crash 2's light): take any corner as moved.
  Any,
};

struct Mode {
  std::uint32_t setup = 0;
  std::uint32_t projectTriangle = 0;
  std::uint32_t projectQuad = 0;
  std::uint32_t drawTriangle = 0;
  std::uint32_t drawQuad = 0;
  Step projectTriangleStep = nullptr;
  Step projectQuadStep = nullptr;
  Step drawTriangleStep = nullptr;
  Step drawQuadStep = nullptr;
  Moves moves = Moves::None;
};

// How a drawn polygon joins the ordering table.
enum class Link : std::uint8_t {
  // Into the lowest slot linked so far, the slots between relinked (Crash 2 0x80042948, Crash 3 0x80041550).
  Sorted,
  // Crash 3 0x800415A4: world 0 at the table's first slot, others into the lower of their slot and the lowest.
  Bucket,
  // Crash 3 0x80041618: into its own slot.
  OwnSlot,
};

struct LinkTail {
  std::uint32_t address = 0;
  Link link = Link::Sorted;
};

// The instructions each retail path segment runs; a path's charge is the sum of its segments.
struct Costs {
  // Dispatcher.
  std::uint32_t prologue = 0;
  std::uint32_t emptyList = 0;
  std::uint32_t beforeSetup = 0;
  std::uint32_t afterSetup = 0;
  std::uint32_t firstDecode = 0;
  std::uint32_t loopTop = 0;
  std::uint32_t loadTriangle = 0;
  std::uint32_t loadQuadFirst = 0;
  std::uint32_t loadQuadLast = 0;
  std::uint32_t loadQuad = 0;
  std::uint32_t nextEntry = 0;
  std::uint32_t linkedFinish = 0;
  std::uint32_t drain = 0;
  std::uint32_t drainAgain = 0;
  std::uint32_t afterLoop = 0;
  std::uint32_t afterLoopUnsorted = 0;
  std::uint32_t linkDownHead = 0;
  std::uint32_t linkDownSlot = 0;
  std::uint32_t epilogue = 0;
  // The next entry's record.
  std::uint32_t decodeQuad = 0;
  std::uint32_t decodeTriangle = 0;
  // Default projectors.
  std::uint32_t projectTriangleHead = 0;
  std::uint32_t projectTriangleCull = 0;
  std::uint32_t projectTriangleVisible = 0;
  std::uint32_t projectTriangleTail = 0;
  std::uint32_t keepFirst = 0;
  std::uint32_t projectQuadHead = 0;
  std::uint32_t projectQuadCull = 0;
  std::uint32_t projectQuadVisible = 0;
  std::uint32_t projectQuadTail = 0;
  // Default drawers.
  std::uint32_t triangleHead = 0;
  std::uint32_t triangleShaded = 0;
  std::uint32_t triangleTextured = 0;
  std::uint32_t triangleTexture = 0;
  std::uint32_t triangleTurn = 0;
  std::uint32_t triangleWords = 0;
  std::uint32_t triangleEnd = 0;
  std::uint32_t quadHead = 0;
  std::uint32_t quadShaded = 0;
  std::uint32_t quadTextured = 0;
  std::uint32_t quadWords = 0;
  std::uint32_t quadEnd = 0;
  std::uint32_t blended = 0;
  // Texture lookup paths.
  std::uint32_t textureFixed = 0;
  std::uint32_t textureHead = 0;
  std::uint32_t textureAnimation = 0;
  std::uint32_t textureFrameLevel = 0;
  std::uint32_t textureLevel = 0;
  std::uint32_t textureEnd = 0;
  // Link tails.
  std::uint32_t linkHead = 0;
  std::uint32_t relinkHead = 0;
  std::uint32_t relinkSlot = 0;
  std::uint32_t linkAppend = 0;
  std::uint32_t bucketHead = 0;
  std::uint32_t bucketCompare = 0;
  std::uint32_t bucketRaise = 0;
  std::uint32_t bucketAppend = 0;
  std::uint32_t bucketFront = 0;
  std::uint32_t ownSlot = 0;
};

// Sway: the sine table, the angle's shift from the vertex sum, and where the triangle's third vertex is read.
struct SwayFacts {
  std::uint32_t sineTable = 0;
  std::uint32_t angleShift = 0;
  bool thirdFromGte = false;
};

// Pulse: the vertex bit that pulses a corner, the first vertex's bit that dims the polygon instead, and the depth it
// dims from (also Crash 2 waves') and over.
struct PulseFacts {
  std::uint32_t pulseBit = 0;
  std::uint32_t dimBit = 0;
  std::uint32_t dimNear = 0;
  std::uint32_t span = 0;
};

// Glow: the scratchpad word holding the corner's colour, the lamps' reach at the first corner and at the later ones,
// the light's shift before tinting and the instructions where the titles' paths differ.
struct GlowFacts {
  std::uint32_t colourWord = 0;
  std::uint32_t firstReach = 0;
  std::uint32_t laterReach = 0;
  std::uint32_t lightShift = 0;
  std::uint32_t cornerHead = 0;
  std::uint32_t flatTriangle = 0;
  std::uint32_t flatQuad = 0;
};

// The zones of a level whose names start with a letter, as pathZones counts it.
struct SideZones {
  std::uint32_t level = 0;
  std::uint32_t letter = 0;
  bool operator==(const SideZones &) const = default;
};

// One title's world renderer: its entry, the guest calls it makes, its frame and scene layout, and the facts where
// the two titles' retail code differs.
struct Title {
  std::string_view owner;
  std::uint32_t drawWorlds = 0;
  std::uint32_t resetOt = 0;
  std::uint32_t resetOtReturn = 0;
  std::uint32_t setupReturn = 0;
  std::uint32_t depthShiftTable = 0;
  // The frame's ordering table, from the frame argument.
  std::uint32_t frameOt = 0;
  // The word holding the current zone, whose + 0x10 points to its world records (copied to scratch::kWorlds).
  std::uint32_t currentZone = 0;
  // Zones inside a closed room, by entry id: the backdrop shows there only through walls the 4:3 view never reached.
  std::span<const std::uint32_t> rooms;
  // The levels whose worlds end inside the wide picture (edge_mirror.h), by the id in the word at `levelId`.
  std::uint32_t levelId = 0;
  std::span<const std::uint32_t> mirrored;
  // The levels mirrored only in the zones of their bonus stages and side paths, and the first letters of such zones'
  // names as an entry's id packs them (its top six bits of 31).
  std::span<const std::uint32_t> mirroredPaths;
  std::span<const std::uint32_t> pathZones;
  // Such zones of one level only, whose first letter means something else in others.
  std::span<const SideZones> sideZones;
  // The word holding the NSD's bucket table (linked_worlds.h); 0 leaves the linked zones' worlds out.
  std::uint32_t nsdBuckets = 0;
  // The levels whose margins hold only what the 4:3 list names and what goes on from it past the edge: it leaves out
  // pieces that stand in the way.
  std::span<const std::uint32_t> listedOnly;
  // The scene's setup word; the four steps follow it.
  std::uint32_t sceneModes = 0;
  // Crash 3: the scene's link tail (copied to scratchpad 0x70) and texture level shift (0x22C).
  std::uint32_t sceneLinkTail = 0;
  std::uint32_t sceneLevelShift = 0;
  // Crash 3 world vertices are in quarter units: VXY and VZ shifted right by 2 before the world offset.
  std::uint32_t vertexShift = 0;
  // Crash 3: ZSF3/ZSF4 set by the dispatcher, AVSZ3/AVSZ4 before the cull and the depth MAC0 >> 15; Crash 2 sums
  // SZ1..SZ3 >> 5.
  bool averageDepth = false;
  std::uint32_t averageScale3 = 0;
  std::uint32_t averageScale4 = 0;
  // Crash 3: the next entry's world bits stored to scratchpad 0x74 as it is decoded.
  bool storesEntryWorld = false;
  std::span<const Mode> modes;
  std::span<const LinkTail> tails;
  Costs costs;
  SwayFacts sway;
  PulseFacts pulse;
  GlowFacts glow;
};

// Which retail path found a texture: fixed, an animation's frame, a depth level of that frame, or a depth level.
enum class TexturePath : std::uint8_t {
  Fixed,
  Frame,
  FrameLevel,
  Level,
};

struct TextureLookup {
  std::uint32_t address = 0;
  TexturePath path = TexturePath::Fixed;
};

// How a polygon left the mode: skipped (to the loop's next entry) or linked by the link tail.
enum class Ending : std::uint8_t {
  Skipped,
  Linked,
};

class Pass {
public:
  Pass(Core &core, const Title &title, psx::present::CullWindow columns)
      : core_(core), title_(title), gte_(core.gte()), memory_(core), screen_(columns) {}

  Core &core() {
    return core_;
  }
  const Title &title() const {
    return title_;
  }
  const Costs &costs() const {
    return title_.costs;
  }
  psx::cpu::Gte &gte() {
    return gte_;
  }

  std::uint32_t scratchWord(std::uint32_t offset) {
    return core_.mem_r32(scratch::kBase + offset);
  }
  void storeScratch(std::uint32_t offset, std::uint32_t value) {
    core_.mem_w32(scratch::kBase + offset, value);
  }
  std::uint32_t word(std::uint32_t address) {
    return core_.mem_r32(address);
  }
  void store(std::uint32_t address, std::uint32_t value) {
    core_.mem_w32(address, value);
  }
  void storeHalf(std::uint32_t address, std::uint32_t value) {
    core_.mem_w16(address, static_cast<std::uint16_t>(value));
  }
  std::int32_t signedHalf(std::uint32_t address) {
    return core_.mem_r16s(address);
  }

  // SWC2 of SXY0..2: the word with its projected place.
  void storeScreen(std::uint32_t address, std::uint32_t entry) {
    memory_.storeVertex(address, gte_.projected(entry));
  }
  // A screen word moved from one guest word to another (LW then SW), its place with it.
  void copyScreen(std::uint32_t to, std::uint32_t from) {
    memory_.storeVertex(to, memory_.loadVertex(from));
  }
  std::uint32_t screen(std::uint32_t entry) {
    return gte_.projected(entry).word();
  }
  std::uint32_t gteData(std::uint32_t reg) {
    return gte_.readData(reg);
  }
  void setGteData(std::uint32_t reg, std::uint32_t value) {
    gte_.writeData(reg, value);
  }
  void setGteControl(std::uint32_t reg, std::uint32_t value) {
    gte_.writeControl(reg, value);
  }
  void command(std::uint32_t instruction) {
    gte_.execute(instruction);
  }
  // CTC2 of the three far colour components.
  void setFarColour(std::uint32_t red, std::uint32_t green, std::uint32_t blue);

  void charge(std::uint32_t instructions) {
    if (!margin_ && captured_ == nullptr) {
      instructions_ += instructions;
    }
  }
  std::uint32_t charged() const {
    return instructions_;
  }

  // The screen test (`ScreenTest`), charging the column test's branch when the rows pass. Crash 3 averages the depth
  // first (AVSZ3 or AVSZ4).
  Cull offScreen(const std::uint32_t *screens, int corners);
  // Whether every corner has a depth the GTE divides by (SZ above H / 2): a left-out polygon can lie behind the eye.
  // A triangle's corners are SZ1..SZ3 after its RTPT; a quad's SZ0..SZ3 after the RTPS of its fourth.
  bool projectable(int corners);
  // Kept by the canvas's columns and rejected by the retail ones: wholly in a margin.
  psx::present::CullWindow columns() const {
    return screen_.columns();
  }
  bool marginOnly(const std::uint32_t *screens, int corners) const {
    const ScreenVerdict verdict = screen_.test(screens, corners);
    return verdict.cull == Cull::Visible && verdict.margin;
  }
  // A polygon only the wider canvas keeps: the guest clock is charged as the retail cull left it.
  bool margin() const {
    return margin_;
  }
  void endPolygon() {
    margin_ = false;
  }
  bool widened() const {
    return screen_.widened();
  }

  // From here the polygons are the sort list's left-outs (world_margins.h): off the guest clock, kept only when they
  // can be projected and reach the margins, and built into `packets` instead of linked; null ends it.
  void captureInto(std::vector<MarginPacket> *packets) {
    captured_ = packets;
  }
  // The nearest slot the walk linked a polygon of world block `world` at; 0 when it linked none.
  std::uint32_t nearestLinked(std::uint32_t world) const {
    return nearest_[worldIndex(world)];
  }
  // The current world block's tables into the registers the loop keeps them in.
  void enterWorld();

  // The vertex's colour from the current world's table (word and halfword of its vertex).
  std::uint32_t vertexColour(int corner);

  // The next entry's record, decoded while the GTE projects ($s4, $s3, $gp and the kind in $t3).
  void decodeNext();
  void decode(std::uint32_t entry, Record &record);
  // The entry's record alone: no store, no charge.
  void read(std::uint32_t entry, Record &record);

  // The ordering table slot of the polygon's depth, slot 0 farthest; returns 1 when clamped.
  std::uint32_t depthSlot();

  // The material's texture (fixed, an animation's frame by the clock, or a depth level's) and which path found it.
  TextureLookup lookupTexture();
  // The same, charged as the default drawers find it.
  std::uint32_t textureAddress();
  // The texture's three words, turned when the scratchpad's rotated flag is set (the second triangle of a quad).
  std::array<std::uint32_t, 3> textureWords(std::uint32_t texture);
  std::array<std::uint32_t, 3> triangleTexture();

  // The scene's link tail: the primitive at `next`, `words` long, linked into the table; ends the polygon.
  void linkPrimitive(std::uint32_t words);
  // The slots from below the lowest linked down to `target`, each pointing to the one above; the slots stored.
  std::uint32_t relinkDown(std::uint32_t target);
  // The primitive at `next`, `words` long, put at the head of the lowest slot.
  void appendAtLowest(std::uint32_t words);
  // The slots below the lowest linked, down to `past` (excluded), each pointing to the one above.
  void linkDown(std::uint32_t past);

  // The polygon in flight. Registers of the retail code: world block $s4 (then the next one's), the tables, the
  // material $s5, the vertex words and halfwords, colours, the pair the dispatcher loaded last (the triangle's third
  // vertex or the quad's fourth), the depth ($ra) and slot ($v0).
  Record current;
  std::uint32_t offsetXy = 0;
  std::uint32_t offsetZ = 0;
  std::uint32_t vertices = 0;
  std::uint32_t colours = 0;
  std::uint32_t animations = 0;
  std::uint32_t textures = 0;
  std::uint32_t material = 0;
  std::array<std::uint32_t, 4> words{};
  std::array<std::uint32_t, 4> halves{};
  std::array<std::uint32_t, 4> colour{};
  std::uint32_t lastXy = 0;
  std::uint32_t lastZ = 0;
  std::uint32_t depth = 0;
  std::uint32_t slot = 0;
  Ending ending = Ending::Skipped;
  // The mode's drawers (scratchpad 0x64 and 0x68) and the scene's link tail.
  Step drawTriangleStep = nullptr;
  Step drawQuadStep = nullptr;
  Link link = Link::Sorted;

  // The upcoming entry ($t3 as the dispatcher reads it) and its record once decoded.
  std::uint32_t upcomingEntry = 0;
  Record upcoming;

  // The frame: ordering table ($fp), next primitive ($s7), lowest slot linked ($t4) and what it points to ($t1).
  std::uint32_t ot = 0;
  std::uint32_t next = 0;
  std::uint32_t lowest = 0;
  std::uint32_t head = 0;

private:
  void linkSorted(std::uint32_t words);
  void linkBucket(std::uint32_t words);
  void linkOwnSlot(std::uint32_t words);

  Core &core_;
  const Title &title_;
  psx::cpu::Gte &gte_;
  psx::present::EmitMemory memory_;
  static std::uint32_t worldIndex(std::uint32_t world) {
    return (world - scratch::kBase - scratch::kWorlds) / kWorldBlockBytes;
  }
  void capture(std::uint32_t words);

  ScreenTest screen_;
  std::vector<MarginPacket> *captured_ = nullptr;
  std::array<std::uint32_t, kMaxWorlds> nearest_{};
  std::uint32_t instructions_ = 0;
  bool margin_ = false;
};

} // namespace crash::world
