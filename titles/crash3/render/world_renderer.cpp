#include "crash3/render/world_renderer.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "crash3/render/world_underwater.h"
#include "native_dispatch.h"
#include "render/world_default.h"
#include "render/world_margins.h"
#include "render/world_modes.h"
#include "render/world_renderer.h"

#include <array>
#include <cstdint>

namespace crash3 {
namespace {

using namespace psx::cpu;
using namespace crash::world;

// Scene modes by the flags func_80021E94 tests (default from func_80011F68).
inline constexpr std::array<Mode, 5> kModes{{
    {exe::Gfx_WorldDefaultSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldDefaultDrawTriangle,
     exe::Gfx_WorldDefaultDrawQuad,
     projectTriangle,
     projectQuad,
     drawTriangle,
     drawQuad},
    {exe::Gfx_WorldSwaySetup,
     exe::Gfx_WorldSwayProjectTriangle,
     exe::Gfx_WorldSwayProjectQuad,
     exe::Gfx_WorldSwayDrawTriangle,
     exe::Gfx_WorldSwayDrawQuad,
     projectSwayTriangle,
     projectSwayQuad,
     drawSwayTriangle,
     drawSwayQuad,
     Moves::Swayed},
    {exe::Gfx_WorldUnderwaterSetup,
     exe::Gfx_WorldUnderwaterProjectTriangle,
     exe::Gfx_WorldUnderwaterProjectQuad,
     exe::Gfx_WorldUnderwaterDrawTriangle,
     exe::Gfx_WorldUnderwaterDrawQuad,
     world::projectUnderwaterTriangle,
     world::projectUnderwaterQuad,
     world::drawUnderwaterTriangle,
     world::drawUnderwaterQuad,
     Moves::Swayed},
    {exe::Gfx_WorldPulseSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldPulseDrawTriangle,
     exe::Gfx_WorldPulseDrawQuad,
     projectTriangle,
     projectQuad,
     drawPulseTriangle,
     drawPulseQuad},
    {exe::Gfx_WorldGlowSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuadKeepFirst,
     exe::Gfx_WorldGlowDrawTriangle,
     exe::Gfx_WorldGlowDrawQuad,
     projectTriangle,
     projectQuadKeepFirst,
     drawGlowTriangle,
     drawGlowQuad},
}};

inline constexpr std::array<LinkTail, 3> kTails{{
    {exe::Gfx_WorldLinkSorted, Link::Sorted},
    {exe::Gfx_WorldLinkBucket, Link::Bucket},
    {exe::Gfx_WorldLinkOwnSlot, Link::OwnSlot},
}};

constexpr Costs kCosts{
    .prologue = run(exe::Gfx_DrawWorlds, 0x0u, 0x80u),
    .emptyList = run(exe::Gfx_DrawWorlds, 0x84u, 0x88u) + run(exe::Gfx_DrawWorlds, 0x8Cu, 0x98u) +
                 run(exe::Gfx_DrawWorlds, 0x63Cu, 0x674u),
    .beforeSetup = run(exe::Gfx_DrawWorlds, 0x9Cu, 0xFCu),
    .afterSetup = run(exe::Gfx_DrawWorlds, 0x100u, 0x17Cu),
    // The first entry's decode is the projectors' with its load and the colour table's.
    .firstDecode = run(exe::Gfx_DrawWorlds, 0x180u, 0x184u) + run(exe::Gfx_DrawWorlds, 0x20Cu, 0x210u),
    .loopTop = run(exe::Gfx_DrawWorlds, 0x214u, 0x228u),
    .loadTriangle = run(exe::Gfx_DrawWorlds, 0x22Cu, 0x334u),
    .loadQuadFirst = run(exe::Gfx_DrawWorlds, 0x380u, 0x390u) + run(exe::Gfx_DrawWorlds, 0x394u, 0x460u) +
                     run(exe::Gfx_DrawWorlds, 0x338u, 0x37Cu),
    .loadQuadLast = run(exe::Gfx_DrawWorlds, 0x380u, 0x390u) + run(exe::Gfx_DrawWorlds, 0x4D4u, 0x5D0u),
    .loadQuad = run(exe::Gfx_DrawWorlds, 0x380u, 0x390u) + run(exe::Gfx_DrawWorlds, 0x394u, 0x460u) +
                run(exe::Gfx_DrawWorlds, 0x464u, 0x4D0u),
    .nextEntry = run(exe::Gfx_DrawWorlds, 0x5D4u, 0x5E0u),
    .linkedFinish = run(exe::Gfx_WorldLinkSorted, 0x4Cu, 0x50u),
    .drain = run(exe::Gfx_DrawWorlds, 0x5E4u, 0x5F0u),
    .drainAgain = run(exe::Gfx_DrawWorlds, 0x5F4u, 0x5F8u),
    .afterLoop = run(exe::Gfx_DrawWorlds, 0x5FCu, 0x614u),
    .afterLoopUnsorted = run(exe::Gfx_DrawWorlds, 0x5FCu, 0x60Cu),
    .linkDownHead = run(exe::Gfx_DrawWorlds, 0x618u, 0x620u),
    .linkDownSlot = run(exe::Gfx_DrawWorlds, 0x624u, 0x630u),
    .epilogue = run(exe::Gfx_DrawWorlds, 0x634u, 0x674u),
    .decodeQuad = run(exe::Gfx_WorldDefaultProjectTriangle, 0x8u, 0x48u) +
                  run(exe::Gfx_WorldDefaultProjectTriangle, 0x78u, 0x88u),
    .decodeTriangle = run(exe::Gfx_WorldDefaultProjectTriangle, 0x8u, 0x20u) +
                      run(exe::Gfx_WorldDefaultProjectTriangle, 0x4Cu, 0x88u),
    .projectTriangleHead = run(exe::Gfx_WorldDefaultProjectTriangle, 0x0u, 0x4u),
    .projectTriangleCull = run(exe::Gfx_WorldDefaultProjectTriangle, 0x8Cu, 0xC4u),
    .projectTriangleVisible = run(exe::Gfx_WorldDefaultProjectTriangle, 0xD0u, 0x110u),
    .projectTriangleTail = run(exe::Gfx_WorldDefaultProjectTriangle, 0x118u, 0x11Cu),
    .keepFirst = run(exe::Gfx_WorldDefaultProjectQuadKeepFirst, 0x0u, 0x4u),
    .projectQuadHead = run(exe::Gfx_WorldDefaultProjectQuad, 0x0u, 0x4u),
    .projectQuadCull = run(exe::Gfx_WorldDefaultProjectQuad, 0x8Cu, 0x104u),
    .projectQuadVisible = run(exe::Gfx_WorldDefaultProjectQuad, 0x110u, 0x160u),
    .projectQuadTail = run(exe::Gfx_WorldDefaultProjectQuad, 0x168u, 0x16Cu),
    .triangleHead = run(exe::Gfx_WorldDefaultDrawTriangle, 0x0u, 0x8u),
    .triangleShaded = run(exe::Gfx_WorldDefaultDrawTriangle, 0xCu, 0x3Cu),
    .triangleTextured = run(exe::Gfx_WorldDefaultDrawTriangle, 0x40u, 0x44u),
    .triangleTexture = run(exe::Gfx_WorldDefaultDrawTriangle, 0xD4u, 0xE4u),
    .triangleTurn = run(exe::Gfx_WorldDefaultDrawTriangle, 0xECu, 0x10Cu),
    .triangleWords = run(exe::Gfx_WorldDefaultDrawTriangle, 0x110u, 0x130u),
    .triangleEnd = run(exe::Gfx_WorldDefaultDrawTriangle, 0x138u, 0x158u),
    .quadHead = run(exe::Gfx_WorldDefaultDrawQuad, 0x0u, 0x8u),
    .quadShaded = run(exe::Gfx_WorldDefaultDrawQuad, 0xCu, 0x3Cu),
    .quadTextured = run(exe::Gfx_WorldDefaultDrawQuad, 0x40u, 0x48u),
    .quadWords = run(exe::Gfx_WorldDefaultDrawQuad, 0xD8u, 0x114u),
    .quadEnd = run(exe::Gfx_WorldDefaultDrawQuad, 0x11Cu, 0x13Cu),
    .blended = 1,
    // The quad's drawer has its own copy of the lookup (0x80041A88..0x80041B10) with the same counts.
    .textureFixed = run(exe::Gfx_WorldDefaultDrawTriangle, 0x48u, 0x54u),
    .textureHead = run(exe::Gfx_WorldDefaultDrawTriangle, 0x58u, 0x74u),
    .textureAnimation = run(exe::Gfx_WorldDefaultDrawTriangle, 0x78u, 0xA4u),
    .textureFrameLevel = run(exe::Gfx_WorldDefaultDrawTriangle, 0xA8u, 0xB4u),
    .textureLevel = run(exe::Gfx_WorldDefaultDrawTriangle, 0xB8u, 0xC4u),
    .textureEnd = run(exe::Gfx_WorldDefaultDrawTriangle, 0xC8u, 0xD0u),
    .linkHead = run(exe::Gfx_WorldLinkSorted, 0x0u, 0x8u),
    .relinkHead = run(exe::Gfx_WorldLinkSorted, 0xCu, 0x18u),
    .relinkSlot = run(exe::Gfx_WorldLinkSorted, 0x1Cu, 0x28u),
    .linkAppend = run(exe::Gfx_WorldLinkSorted, 0x2Cu, 0x38u),
    .bucketHead = run(exe::Gfx_WorldLinkBucket, 0x0u, 0xCu),
    .bucketCompare = run(exe::Gfx_WorldLinkBucket, 0x10u, 0x14u),
    .bucketRaise = run(exe::Gfx_WorldLinkBucket, 0x18u, 0x18u),
    .bucketAppend = run(exe::Gfx_WorldLinkBucket, 0x1Cu, 0x2Cu),
    .bucketFront = run(exe::Gfx_WorldLinkBucket, 0x48u, 0x58u),
    .ownSlot = run(exe::Gfx_WorldLinkOwnSlot, 0x0u, 0x14u),
};

// N. Tropy, the underwater levels, the prehistoric bonus level and the opening (render/far_mirror.h has the levels
// without a world).
inline constexpr std::array<std::uint32_t, 5> kMirrored{0x04u, 0x0Eu, 0x1Cu, 0x26u, 0x28u};
// The warp room and the motorcycle levels: polygons the 4:3 list leaves out reach into its picture there, so the
// margins would show them cut off straight at its edge.
inline constexpr std::array<std::uint32_t, 5> kListedOnly{0x02u, 0x14u, 0x15u, 0x20u, 0x25u};

inline constexpr Title kTitle{
    .owner = "Crash 3 world renderer",
    .drawWorlds = exe::Gfx_DrawWorlds,
    .resetOt = exe::Gfx_ResetOt,
    .resetOtReturn = exe::Gfx_DrawWorlds + 0x8Cu,
    .setupReturn = exe::Gfx_DrawWorlds + 0x100u,
    .depthShiftTable = exe::g_WorldDepthShifts,
    .frameOt = 0x20u,
    .currentZone = exe::g_CurrentZone,
    .levelId = exe::g_LevelId,
    .mirrored = kMirrored,
    .listedOnly = kListedOnly,
    .sceneModes = 0x14u,
    .sceneLinkTail = 0x28u,
    .sceneLevelShift = 0x30u,
    .vertexShift = 2u,
    .averageDepth = true,
    .averageScale3 = 0x555u,
    .averageScale4 = 0x400u,
    .storesEntryWorld = true,
    .modes = kModes,
    .tails = kTails,
    .costs = kCosts,
    .sway = {.sineTable = exe::g_SinTable, .angleShift = 2u, .thirdFromGte = true},
    .pulse = {.pulseBit = kBit18, .dimBit = kBit19, .dimNear = 0x96u, .span = 0xB6u},
    .glow = {.colourWord = scratch::kCornerColour,
             .firstReach = 0x834u,
             .laterReach = 0x514u,
             .lightShift = 2u,
             .cornerHead = run(exe::Gfx_WorldGlowLight, 0xD4u, 0xE0u),
             .flatTriangle = run(exe::Gfx_WorldGlowLight, 0x1E8u, 0x218u),
             .flatQuad = run(exe::Gfx_WorldGlowLight, 0x250u, 0x280u)},
};

void draw(Core *core) {
  drawWorlds(*core, kTitle);
}

void resetOt(Core *core) {
  resetOrderingTable(*core, kTitle);
}

} // namespace

void WorldRenderer::registerOverrides(Core &core) {
  installNativeOverride(core, kTitle.drawWorlds, kTitle.owner, draw, NativeReturn::Void);
  installNativeOverride(core, kTitle.resetOt, kTitle.owner, resetOt, NativeReturn::Void);
}

} // namespace crash3
