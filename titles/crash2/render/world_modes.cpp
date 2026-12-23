// The scene modes that recolour corners or move vertices before the default steps (crash2-decomp
// docs/notes/world-renderer.md, "Modes"). Instruction charges follow the retail paths; where the retail code skips a
// CTC2 that would rewrite the same far colour, the write here is repeated, which leaves the GTE the same.
#include "crash2/render/world_steps.h"

#include "crash2/entry/executable_symbols.h"
#include "gte_registers.h"

namespace crash2::world {
namespace {

using psx::gte::kDcpl;
using psx::gte::kDpcs;

inline constexpr std::uint32_t kShiftMask = 31u;

// RGBC loaded, DPCS run, RGB2 returned.
std::uint32_t depthCue(Pass &pass, std::uint32_t colour) {
  pass.setGteData(psx::gte::kRgbc, colour);
  pass.command(kDpcs);
  return pass.gteData(psx::gte::kRgb2);
}

// ---- Fog: each corner toward 0xFF0 (bit 18) or 0x200 by the scene's depth.

inline constexpr std::uint32_t kFogBright = 0xFF0u;
inline constexpr std::uint32_t kFogDark = 0x200u;

void fogCorners(Pass &pass, int corners) {
  pass.charge(run(exe::Gfx_WorldFogDrawTriangle, 0x0u, 0x10u));
  pass.setGteData(psx::gte::kIr0, pass.scratchWord(scratch::kShade));
  bool previous = false;
  for (int corner = 0; corner < corners; ++corner) {
    const bool bright = (pass.words[corner] & kBit18) != 0u;
    if (corner == 0) {
      pass.charge(bright ? run(exe::Gfx_WorldFogDrawTriangle, 0x8Cu, 0xB0u)
                         : run(exe::Gfx_WorldFogDrawTriangle, 0x14u, 0x34u));
    } else {
      pass.charge(bright == previous ? run(exe::Gfx_WorldFogDrawTriangle, 0xC0u, 0xDCu)
                                     : run(exe::Gfx_WorldFogDrawTriangle, 0x38u, 0x60u));
    }
    const std::uint32_t far = bright ? kFogBright : kFogDark;
    pass.setFarColour(far, far, far);
    pass.colour[corner] = depthCue(pass, pass.colour[corner]);
    previous = bright;
  }
}

// ---- Depth fog: corners past the start depth fogged by how far (shifted into IR0).

bool depthFogCorner(Pass &pass, int corner, const std::array<std::uint32_t, 4> &depths) {
  const std::uint32_t past = depths[corner] - pass.scratchWord(scratch::kFogStart);
  if (negative(past)) {
    return false;
  }
  pass.setGteData(psx::gte::kRgbc, pass.colour[corner]);
  pass.setGteData(psx::gte::kIr0, past << (pass.scratchWord(scratch::kFogShift) & kShiftMask));
  pass.command(kDpcs);
  pass.colour[corner] = pass.gteData(psx::gte::kRgb2);
  return true;
}

inline constexpr std::uint32_t kLampReach = 0x1320u;

// 0x80042D10: a corner lit by the two lamps from its vertex's vector; the result in RGB2 (left as it was for a vertex
// with bit 18).
void lampCorner(Pass &pass, const Point &at, std::uint32_t vertex) {
  if ((vertex & kBit19) != 0u) {
    pass.charge(run(exe::Gfx_WorldLampCorner, 0x0u, 0x8u) + run(exe::Gfx_WorldLampCorner, 0x140u, 0x170u));
    pass.setFarColour(pass.scratchWord(scratch::kTintFar),
                      pass.scratchWord(scratch::kTintFar + 4u),
                      pass.scratchWord(scratch::kTintFar + 8u));
    pass.setGteData(psx::gte::kIr0, pass.scratchWord(scratch::kTint));
    pass.setGteData(psx::gte::kRgbc, pass.scratchWord(scratch::kCameraZ));
    pass.command(kDpcs);
    return;
  }
  if ((vertex & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldLampCorner, 0x0u, 0x10u) + run(exe::Gfx_WorldLampCorner, 0x138u, 0x13Cu));
    return;
  }
  pass.charge(run(exe::Gfx_WorldLampCorner, 0x0u, 0x10u));
  const Reach first = reach(at,
                            {.xy = pass.scratchWord(scratch::kLamp1Xy),
                             .z = pass.scratchWord(scratch::kLamp1Z),
                             .start = kLampReach,
                             .flat = kLampFlat});
  pass.charge(first.instructions(run(exe::Gfx_WorldLampCorner, 0x14u, 0x1Cu)) + (first.out() ? 1u : 0u));
  const Reach second = reach(at,
                             {.xy = pass.scratchWord(scratch::kLamp2Xy),
                              .z = pass.scratchWord(scratch::kLamp2Z),
                              .start = kLampReach,
                              .flat = kLampFlat});
  pass.charge(second.instructions(run(exe::Gfx_WorldLampCorner, 0x64u, 0x70u)) + (second.out() ? 1u : 0u));
  const std::uint32_t light = (first.out() ? 0u : first.left) + (second.out() ? 0u : second.left);
  pass.charge(run(exe::Gfx_WorldLampCorner, 0xB8u, 0xC0u));
  if (light == 0u) {
    pass.charge(run(exe::Gfx_WorldLampCorner, 0x118u, 0x120u));
    pass.setGteData(psx::gte::kIr1, pass.scratchWord(scratch::kLampFar));
    pass.setGteData(psx::gte::kIr2, pass.scratchWord(scratch::kLampFar + 4u));
    pass.setGteData(psx::gte::kIr3, pass.scratchWord(scratch::kLampFar + 8u));
  } else {
    const std::uint32_t between = kLampFull - light;
    pass.charge(run(exe::Gfx_WorldLampCorner, 0xC4u, 0xCCu));
    if (static_cast<std::int32_t>(between) <= 0) {
      pass.charge(run(exe::Gfx_WorldLampCorner, 0x104u, 0x114u));
      pass.setGteData(psx::gte::kIr1, pass.scratchWord(scratch::kLampFull));
      pass.setGteData(psx::gte::kIr2, pass.scratchWord(scratch::kLampFull + 4u));
      pass.setGteData(psx::gte::kIr3, pass.scratchWord(scratch::kLampFull + 8u));
    } else {
      pass.charge(run(exe::Gfx_WorldLampCorner, 0xD0u, 0x100u));
      pass.setFarColour(pass.scratchWord(scratch::kLampFar),
                        pass.scratchWord(scratch::kLampFar + 4u),
                        pass.scratchWord(scratch::kLampFar + 8u));
      pass.setGteData(psx::gte::kRgbc, pass.scratchWord(scratch::kShade));
      pass.setGteData(psx::gte::kIr0, between);
      pass.command(kDpcs);
    }
  }
  pass.charge(run(exe::Gfx_WorldLampCorner, 0x124u, 0x13Cu));
  pass.setGteData(psx::gte::kIr0, 0);
  pass.setGteData(psx::gte::kRgbc, pass.scratchWord(scratch::kCameraZ));
  pass.command(kDcpl);
}

// The lit modes keep the vertices' words, the next entry's kind and the depth in the scratchpad.

void lampColours(Pass &pass, int corners) {
  keepLit(pass, corners);
  const std::array<Point, 4> points = litVectors(pass, corners);
  for (int corner = 0; corner < corners; ++corner) {
    pass.storeScratch(scratch::kCameraZ, pass.colour[corner]);
    lampCorner(pass, points[corner], pass.scratchWord(scratch::kLitWords + static_cast<std::uint32_t>(corner) * 4u));
    pass.colour[corner] = pass.gteData(psx::gte::kRgb2);
  }
}

// ---- Waves: bit 18's vertices moved along y by the scratchpad's wave table.

std::uint32_t waved(Pass &pass, std::uint32_t xy, std::uint32_t phase) {
  const std::uint32_t index = (((xy >> 16) + phase + xy) >> 4) & 0xFu;
  return xy + (static_cast<std::uint32_t>(pass.core().mem_r8(scratch::kBase + scratch::kWaves + index)) << 16);
}

void waveVector(Pass &pass, std::uint32_t vector, std::uint32_t phase) {
  pass.setGteData(vector, waved(pass, pass.gteData(vector), phase));
}

} // namespace

void drawFogTriangle(Pass &pass) {
  fogCorners(pass, 3);
  drawTriangle(pass);
}

void drawFogQuad(Pass &pass) {
  fogCorners(pass, 4);
  drawQuad(pass);
}

void drawDepthFogTriangle(Pass &pass) {
  pass.charge(run(exe::Gfx_WorldDepthFogDrawTriangle, 0x0u, 0x18u) +
              run(exe::Gfx_WorldDepthFogDrawTriangle, 0x34u, 0x40u) +
              run(exe::Gfx_WorldDepthFogDrawTriangle, 0x5Cu, 0x64u));
  const std::uint32_t sz1 = pass.gteData(psx::gte::kSz1);
  const std::uint32_t sz2 = pass.gteData(psx::gte::kSz2);
  const std::uint32_t sz3 = pass.gteData(psx::gte::kSz3);
  const std::array<std::uint32_t, 4> depths{sz1, sz2, sz3, 0};
  bool fogged = false;
  for (int corner = 0; corner < 3; ++corner) {
    fogged = depthFogCorner(pass, corner, depths);
    if (fogged) {
      pass.charge(run(exe::Gfx_WorldDepthFogDrawTriangle, 0x1Cu, 0x30u));
    }
  }
  if (!fogged) {
    drawTriangle(pass);
    return;
  }
  pass.charge(run(exe::Gfx_WorldDepthFogDrawTriangle, 0x80u, 0x8Cu));
  if ((pass.colour[0] | pass.colour[1] | pass.colour[2]) != 0u) {
    drawTriangle(pass);
    return;
  }
  pass.charge(run(exe::Gfx_WorldDepthFogDrawTriangle, 0x90u, 0xACu));
  drawFlatTriangle(pass);
}

void drawDepthFogQuad(Pass &pass) {
  pass.charge(run(exe::Gfx_WorldDepthFogDrawQuad, 0x0u, 0x18u) + run(exe::Gfx_WorldDepthFogDrawQuad, 0x34u, 0x40u) +
              run(exe::Gfx_WorldDepthFogDrawQuad, 0x5Cu, 0x68u) + run(exe::Gfx_WorldDepthFogDrawQuad, 0x84u, 0x8Cu));
  const std::array<std::uint32_t, 4> depths{pass.scratchWord(scratch::kQuadFirstZ),
                                            pass.gteData(psx::gte::kSz1),
                                            pass.gteData(psx::gte::kSz2),
                                            pass.gteData(psx::gte::kSz3)};
  bool fogged = false;
  for (int corner = 0; corner < 4; ++corner) {
    fogged = depthFogCorner(pass, corner, depths);
    if (fogged) {
      pass.charge(run(exe::Gfx_WorldDepthFogDrawQuad, 0x1Cu, 0x30u));
    }
  }
  if (!fogged) {
    drawQuad(pass);
    return;
  }
  pass.charge(run(exe::Gfx_WorldDepthFogDrawQuad, 0xA8u, 0xB4u));
  if ((pass.colour[0] | pass.colour[1] | pass.colour[2] | pass.colour[3]) != 0u) {
    drawQuad(pass);
    return;
  }
  pass.charge(run(exe::Gfx_WorldDepthFogDrawQuad, 0xB8u, 0xD4u));
  drawFlatQuad(pass);
}

void drawTintTriangle(Pass &pass) {
  pass.charge(run(exe::Gfx_WorldTintDrawTriangle, 0x0u, 0x10u) + run(exe::Gfx_WorldTintDrawTriangle, 0x1Cu, 0x28u) +
              run(exe::Gfx_WorldTintDrawTriangle, 0x34u, 0x40u) + run(exe::Gfx_WorldTintDrawTriangle, 0x4Cu, 0x50u) +
              2u * markedCount(pass, 3, VertexBit{kBit19}));
  pass.setGteData(psx::gte::kIr0, pass.scratchWord(scratch::kTint));
  cueMarked(pass, 3, VertexBit{kBit19});
  drawTriangle(pass);
}

void drawTintQuad(Pass &pass) {
  pass.charge(run(exe::Gfx_WorldTintDrawQuad, 0x0u, 0x10u) + run(exe::Gfx_WorldTintDrawQuad, 0x1Cu, 0x28u) +
              run(exe::Gfx_WorldTintDrawQuad, 0x34u, 0x40u) + run(exe::Gfx_WorldTintDrawQuad, 0x4Cu, 0x58u) +
              run(exe::Gfx_WorldTintDrawQuad, 0x64u, 0x68u) + 2u * markedCount(pass, 4, VertexBit{kBit19}));
  pass.setGteData(psx::gte::kIr0, pass.scratchWord(scratch::kTint));
  cueMarked(pass, 4, VertexBit{kBit19});
  drawQuad(pass);
}

namespace {

inline constexpr std::uint32_t kWaveSpan = 0x3A0u;

// All-bit-19 polygons dim by depth.
void wavePolygon(Pass &pass, int corners, Step draw) {
  std::uint32_t all = ~0u;
  for (int corner = 0; corner < corners; ++corner) {
    all &= pass.words[corner];
  }
  pass.charge(corners == 4 ? run(exe::Gfx_WorldWaveDrawQuad, 0x0u, 0x14u)
                           : run(exe::Gfx_WorldWaveDrawTriangle, 0x0u, 0x10u));
  if ((all & kBit19) == 0u) {
    draw(pass);
    return;
  }
  pass.charge(2);
  if (!dimCorners(pass, corners, DimSpan{kWaveSpan})) {
    return;
  }
  draw(pass);
}

} // namespace

void drawLampTriangle(Pass &pass) {
  pass.charge(run(exe::Gfx_WorldLampDrawTriangle, 0x0u, 0x34u) +
              2u * run(exe::Gfx_WorldLampDrawTriangle, 0x38u, 0x4Cu) +
              run(exe::Gfx_WorldLampDrawTriangle, 0x68u, 0x80u));
  lampColours(pass, 3);
  drawTriangle(pass);
}

void drawLampQuad(Pass &pass) {
  pass.charge(run(exe::Gfx_WorldLampDrawQuad, 0x0u, 0x38u) + 3u * run(exe::Gfx_WorldLampDrawQuad, 0x3Cu, 0x50u) +
              run(exe::Gfx_WorldLampDrawQuad, 0x84u, 0x9Cu));
  lampColours(pass, 4);
  drawQuad(pass);
}

void projectWaveTriangle(Pass &pass) {
  const std::uint32_t phase = pass.scratchWord(scratch::kPhase);
  pass.charge(run(exe::Gfx_WorldWaveProjectTriangle, 0x0u, 0xCu) +
              2u * run(exe::Gfx_WorldWaveProjectTriangle, 0x44u, 0x48u));
  if ((pass.words[0] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectTriangle, 0x10u, 0x40u));
    waveVector(pass, psx::gte::kVxy0, phase);
  }
  if ((pass.words[1] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectTriangle, 0x4Cu, 0x7Cu));
    waveVector(pass, psx::gte::kVxy1, phase);
  }
  if ((pass.words[2] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectTriangle, 0x88u, 0xB4u));
    pass.lastXy = waved(pass, pass.lastXy, phase);
    pass.setGteData(psx::gte::kVxy2, pass.lastXy);
  }
  projectTriangle(pass);
}

void projectWaveQuad(Pass &pass) {
  const std::uint32_t phase = pass.scratchWord(scratch::kPhase);
  pass.charge(run(exe::Gfx_WorldWaveProjectQuad, 0x0u, 0xCu) + 3u * run(exe::Gfx_WorldWaveProjectQuad, 0x44u, 0x48u));
  if ((pass.words[0] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectQuad, 0x10u, 0x40u));
    waveVector(pass, psx::gte::kVxy0, phase);
  }
  if ((pass.words[1] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectQuad, 0x4Cu, 0x7Cu));
    waveVector(pass, psx::gte::kVxy1, phase);
  }
  if ((pass.words[2] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectQuad, 0x88u, 0xB8u));
    waveVector(pass, psx::gte::kVxy2, phase);
  }
  if ((pass.words[3] & kBit18) != 0u) {
    pass.charge(run(exe::Gfx_WorldWaveProjectQuad, 0xC4u, 0xE8u));
    pass.lastXy = waved(pass, pass.lastXy, phase);
  }
  projectQuad(pass);
}

void drawWaveTriangle(Pass &pass) {
  wavePolygon(pass, 3, drawTriangle);
}

void drawWaveQuad(Pass &pass) {
  wavePolygon(pass, 4, drawQuad);
}

} // namespace crash2::world
