#include "crash2/render/world_renderer.h"

#include "core.h"
#include "crash2/entry/executable_symbols.h"
#include "crash2/render/world_steps.h"
#include "native_dispatch.h"
#include "render/world_margins.h"
#include "render/world_renderer.h"

#include <array>
#include <cstdint>

namespace crash2 {
namespace {

using namespace psx::cpu;
using crash::world::Costs;
using crash::world::Mode;
using crash::world::run;

inline constexpr std::array<Mode, 10> kModes{{
    {exe::Gfx_WorldDefaultSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldDefaultDrawTriangle,
     exe::Gfx_WorldDefaultDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuad,
     crash::world::drawTriangle,
     crash::world::drawQuad},
    {exe::Gfx_WorldFogSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldFogDrawTriangle,
     exe::Gfx_WorldFogDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuad,
     world::drawFogTriangle,
     world::drawFogQuad},
    {exe::Gfx_WorldDepthFogSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldDepthFogDrawTriangle,
     exe::Gfx_WorldDepthFogDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuad,
     world::drawDepthFogTriangle,
     world::drawDepthFogQuad},
    {exe::Gfx_WorldTintSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldTintDrawTriangle,
     exe::Gfx_WorldTintDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuad,
     world::drawTintTriangle,
     world::drawTintQuad},
    {exe::Gfx_WorldPulseSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuad,
     exe::Gfx_WorldPulseDrawTriangle,
     exe::Gfx_WorldPulseDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuad,
     world::drawPulseTriangle,
     world::drawPulseQuad},
    {exe::Gfx_WorldLampSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuadKeepFirst,
     exe::Gfx_WorldLampDrawTriangle,
     exe::Gfx_WorldLampDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuadKeepFirst,
     world::drawLampTriangle,
     world::drawLampQuad},
    {exe::Gfx_WorldGlowSetup,
     exe::Gfx_WorldDefaultProjectTriangle,
     exe::Gfx_WorldDefaultProjectQuadKeepFirst,
     exe::Gfx_WorldGlowDrawTriangle,
     exe::Gfx_WorldGlowDrawQuad,
     crash::world::projectTriangle,
     crash::world::projectQuadKeepFirst,
     world::drawGlowTriangle,
     world::drawGlowQuad},
    {exe::Gfx_WorldWaveSetup,
     exe::Gfx_WorldWaveProjectTriangle,
     exe::Gfx_WorldWaveProjectQuad,
     exe::Gfx_WorldWaveDrawTriangle,
     exe::Gfx_WorldWaveDrawQuad,
     world::projectWaveTriangle,
     world::projectWaveQuad,
     world::drawWaveTriangle,
     world::drawWaveQuad,
     crash::world::Moves::Waved},
    {exe::Gfx_WorldSwaySetup,
     exe::Gfx_WorldSwayProjectTriangle,
     exe::Gfx_WorldSwayProjectQuad,
     exe::Gfx_WorldSwayDrawTriangle,
     exe::Gfx_WorldSwayDrawQuad,
     world::projectSwayTriangle,
     world::projectSwayQuad,
     world::drawSwayTriangle,
     world::drawSwayQuad,
     crash::world::Moves::Swayed},
    {exe::Gfx_WorldLightSetup,
     exe::Gfx_WorldLightProjectTriangle,
     exe::Gfx_WorldLightProjectQuad,
     exe::Gfx_WorldDefaultDrawTriangle,
     exe::Gfx_WorldDefaultDrawQuad,
     world::projectLightTriangle,
     world::projectLightQuad,
     crash::world::drawTriangle,
     crash::world::drawQuad,
     crash::world::Moves::Any},
}};

constexpr Costs kCosts{
    .prologue = run(exe::Gfx_DrawWorlds, 0x0u, 0x70u),
    .emptyList = run(exe::Gfx_DrawWorlds, 0x74u, 0x78u) + run(exe::Gfx_DrawWorlds, 0x7Cu, 0x88u) +
                 run(exe::Gfx_DrawWorlds, 0x588u, 0x5C0u),
    .beforeSetup = run(exe::Gfx_DrawWorlds, 0x8Cu, 0xDCu),
    .afterSetup = run(exe::Gfx_DrawWorlds, 0xE0u, 0x17Cu),
    .firstDecode = run(exe::Gfx_DrawWorlds, 0x1D4u, 0x1ECu),
    .loopTop = run(exe::Gfx_DrawWorlds, 0x1F0u, 0x204u),
    .loadTriangle = run(exe::Gfx_DrawWorlds, 0x208u, 0x2ECu),
    .loadQuadFirst = run(exe::Gfx_DrawWorlds, 0x334u, 0x344u) + run(exe::Gfx_DrawWorlds, 0x348u, 0x3F4u) +
                     run(exe::Gfx_DrawWorlds, 0x2F0u, 0x330u),
    .loadQuadLast = run(exe::Gfx_DrawWorlds, 0x334u, 0x344u) + run(exe::Gfx_DrawWorlds, 0x458u, 0x530u),
    .loadQuad = run(exe::Gfx_DrawWorlds, 0x334u, 0x344u) + run(exe::Gfx_DrawWorlds, 0x348u, 0x3F4u) +
                run(exe::Gfx_DrawWorlds, 0x3F8u, 0x454u),
    .nextEntry = run(exe::Gfx_DrawWorlds, 0x534u, 0x540u),
    .linkedFinish = run(exe::Gfx_WorldDefaultDrawQuad, 0x17Cu, 0x180u),
    .drain = run(exe::Gfx_DrawWorlds, 0x544u, 0x550u),
    .drainAgain = run(exe::Gfx_DrawWorlds, 0x554u, 0x558u),
    .afterLoop = run(exe::Gfx_DrawWorlds, 0x55Cu, 0x560u),
    .linkDownHead = run(exe::Gfx_DrawWorlds, 0x564u, 0x56Cu),
    .linkDownSlot = run(exe::Gfx_DrawWorlds, 0x570u, 0x57Cu),
    .epilogue = run(exe::Gfx_DrawWorlds, 0x580u, 0x5C0u),
    .decodeQuad = run(exe::Gfx_WorldDefaultProjectTriangle, 0x20u, 0x44u),
    .decodeTriangle = run(exe::Gfx_WorldDefaultProjectTriangle, 0x48u, 0x70u),
    .projectTriangleHead = run(exe::Gfx_WorldDefaultProjectTriangle, 0x0u, 0x1Cu),
    .projectTriangleCull = run(exe::Gfx_WorldDefaultProjectTriangle, 0x74u, 0xBCu),
    .projectTriangleVisible = run(exe::Gfx_WorldDefaultProjectTriangle, 0xC8u, 0x118u),
    .projectTriangleTail = run(exe::Gfx_WorldDefaultProjectTriangle, 0x120u, 0x124u),
    .keepFirst = run(exe::Gfx_WorldDefaultProjectQuadKeepFirst, 0x0u, 0x4u),
    .projectQuadHead = run(exe::Gfx_WorldDefaultProjectQuad, 0x0u, 0x1Cu),
    .projectQuadCull = run(exe::Gfx_WorldDefaultProjectQuad, 0x74u, 0xFCu),
    .projectQuadVisible = run(exe::Gfx_WorldDefaultProjectQuad, 0x108u, 0x168u),
    .projectQuadTail = run(exe::Gfx_WorldDefaultProjectQuad, 0x170u, 0x174u),
    .triangleHead = run(exe::Gfx_WorldDefaultDrawTriangle, 0x0u, 0x8u),
    .triangleShaded = run(exe::Gfx_WorldDefaultDrawTriangle, 0xCu, 0x38u),
    .triangleTextured = run(exe::Gfx_WorldDefaultDrawTriangle, 0x3Cu, 0x40u),
    .triangleTexture = run(exe::Gfx_WorldDefaultDrawTriangle, 0xCCu, 0xE0u),
    .triangleTurn = run(exe::Gfx_WorldDefaultDrawTriangle, 0xE4u, 0x104u),
    .triangleWords = run(exe::Gfx_WorldDefaultDrawTriangle, 0x108u, 0x128u),
    .triangleEnd = run(exe::Gfx_WorldDefaultDrawTriangle, 0x130u, 0x14Cu),
    .quadHead = run(exe::Gfx_WorldDefaultDrawQuad, 0x0u, 0x8u),
    .quadShaded = run(exe::Gfx_WorldDefaultDrawQuad, 0xCu, 0x38u),
    .quadTextured = run(exe::Gfx_WorldDefaultDrawQuad, 0x3Cu, 0x44u),
    .quadWords = run(exe::Gfx_WorldDefaultDrawQuad, 0xD0u, 0x10Cu),
    .quadEnd = run(exe::Gfx_WorldDefaultDrawQuad, 0x114u, 0x12Cu),
    .blended = 1,
    .textureFixed = run(exe::Gfx_WorldDefaultDrawTriangle, 0x44u, 0x50u),
    .textureHead = run(exe::Gfx_WorldDefaultDrawTriangle, 0x54u, 0x6Cu),
    .textureAnimation = run(exe::Gfx_WorldDefaultDrawTriangle, 0x70u, 0x9Cu),
    .textureFrameLevel = run(exe::Gfx_WorldDefaultDrawTriangle, 0xA0u, 0xACu),
    .textureLevel = run(exe::Gfx_WorldDefaultDrawTriangle, 0xB0u, 0xBCu),
    .textureEnd = run(exe::Gfx_WorldDefaultDrawTriangle, 0xC0u, 0xC8u),
    .linkHead = run(exe::Gfx_WorldDefaultDrawQuad, 0x130u, 0x138u),
    .relinkHead = run(exe::Gfx_WorldDefaultDrawQuad, 0x13Cu, 0x148u),
    .relinkSlot = run(exe::Gfx_WorldDefaultDrawQuad, 0x14Cu, 0x158u),
    .linkAppend = run(exe::Gfx_WorldDefaultDrawQuad, 0x15Cu, 0x168u),
};

// The opening beach and the snow levels 0x15 and 0x18 end inside a wide picture; the space chase leaves out the passed
// tunnel's pieces.
inline constexpr std::array<std::uint32_t, 6> kMirrored{0x02u, 0x06u, 0x09u, 0x15u, 0x18u, 0x29u};
// The levels whose bonus stage or side path, seen from the side, has walls that stop near the 4:3 edge where it starts
// and ends. Not the whole level: they open in rooms with half-transparent ice, and a mirror image shows through that.
inline constexpr std::array<std::uint32_t, 15> kMirroredPaths{
    0x0Au, 0x0Du, 0x0Eu, 0x10u, 0x11u, 0x13u, 0x17u, 0x19u, 0x1Bu, 0x1Eu, 0x1Fu, 0x20u, 0x21u, 0x23u, 0x24u};
// Bonus stages are B or T, side paths h, H, l, L, s, S and Z; the other zones' names start with a digit.
inline constexpr std::array<std::uint32_t, 9> kPathZones{37u, 55u, 17u, 43u, 21u, 47u, 28u, 54u, 61u};
// The ice caves' stretches seen from the side, and 0x0E's way in (`a`), by the letter their zones' names start with.
inline constexpr std::array<crash::world::SideZones, 4> kSideZones{{{.level = 0x0Eu, .letter = 1u},
                                                                    {.level = 0x0Eu, .letter = 10u},
                                                                    {.level = 0x11u, .letter = 2u},
                                                                    {.level = 0x13u, .letter = 2u}}};
// NsfLevel's word before the level's header by 0xC (crash2-decomp src/game/800123F0.c, Nsf_LookupEid).
inline constexpr std::uint32_t kNsdBuckets = exe::g_LevelHeader - 0x0Cu;
inline constexpr std::array<std::uint32_t, 1> kListedOnly{0x07u};

// The rooms the levels with a sky start in, by the zone the level's data starts the player in.
inline constexpr std::array<std::uint32_t, 11> kRooms{
    0x000FC67Bu, // 01_cZ, level 0x0C
    0x0007C77Bu, // 00_eZ, level 0x0E
    0x0017C7FBu, // 02_fZ, level 0x0F
    0x0057C8FBu, // 0a_hZ, level 0x11
    0x0057CAFBu, // 0a_lZ, level 0x15
    0x000FCB7Bu, // 01_mZ, level 0x16
    0x000FCEFBu, // 01_tZ, level 0x1D
    0x000FCF7Bu, // 01_uZ, level 0x1E
    0x000FD17Bu, // 01_yZ, level 0x22
    0x0057D27Bu, // 0a_AZ, level 0x24
    0x000FD2FBu, // 01_BZ, level 0x25
};

inline constexpr crash::world::Title kTitle{
    .owner = "Crash 2 Gfx_DrawWorlds",
    .drawWorlds = exe::Gfx_DrawWorlds,
    .resetOt = exe::Gfx_ResetOt,
    .resetOtReturn = exe::Gfx_DrawWorlds + 0x7Cu,
    .setupReturn = exe::Gfx_DrawWorlds + 0xE0u,
    .depthShiftTable = exe::g_WorldDepthShifts,
    .frameOt = 0x18u,
    .currentZone = exe::g_CurrentZone,
    .rooms = kRooms,
    .levelId = exe::g_LevelId,
    .mirrored = kMirrored,
    .mirroredPaths = kMirroredPaths,
    .pathZones = kPathZones,
    .sideZones = kSideZones,
    .nsdBuckets = kNsdBuckets,
    .listedOnly = kListedOnly,
    .sceneModes = 0x10u,
    .modes = kModes,
    .costs = kCosts,
    .sway = {.sineTable = exe::g_SinTable, .angleShift = 4u},
    .pulse = {.pulseBit = crash::world::kBit19, .dimBit = crash::world::kBit18, .dimNear = 0x258u, .span = 0x2D8u},
    .glow = {.colourWord = crash::world::scratch::kCameraZ,
             .firstReach = 0x15E0u,
             .laterReach = 0x12C0u,
             .cornerHead = run(exe::Gfx_WorldGlowLight, 0xD4u, 0xDCu),
             .flatTriangle = run(exe::Gfx_WorldGlowLight, 0x1E4u, 0x210u),
             .flatQuad = run(exe::Gfx_WorldGlowLight, 0x248u, 0x274u)},
};

void draw(Core *core) {
  crash::world::drawWorlds(*core, kTitle);
}
void resetOt(Core *core) {
  crash::world::resetOrderingTable(*core, kTitle);
}

} // namespace

void WorldRenderer::registerOverrides(Core &core) {
  installNativeOverride(core, kTitle.drawWorlds, kTitle.owner, draw, NativeReturn::Void);
  installNativeOverride(core, kTitle.resetOt, kTitle.owner, resetOt, NativeReturn::Void);
}

} // namespace crash2
