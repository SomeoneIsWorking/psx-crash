// frame_facts.h — Crash 1's frame loop and draw inputs. Names from external/crash-bandicoot-decomp
// (configs/USA/sym.main.txt, src/main/core/main.c CORE_Loop, src/main/render/frame_update.c Gpu_Update,
// src/main/gool/entries_AAE0.c GOOL_InitAllocTable, src/main/gool/physics.c GoolObj); code sites from the retail
// executable's disassembly.
#pragma once

#include "crash1/entry/executable_symbols.h"

#include <array>
#include <cstdint>

namespace crash1::frame_facts {

inline constexpr std::uint32_t kCoreLoop = exe::CORE_Loop;
// CORE_Loop's jal Gfx_UpdateMatrices after Cam_Update: the picture half's first block.
inline constexpr std::uint32_t kMatricesCall = exe::CORE_Loop + 0x3F8u;
// CORE_Loop's jal Gool_UpdateObjects; the call returns to the Title_Update test.
inline constexpr std::uint32_t kObjectsReturn = exe::CORE_Loop + 0x518u;
// CORE_Loop's jal Gpu_Update, the iteration's last call.
inline constexpr std::uint32_t kGpuUpdateCall = exe::CORE_Loop + 0x544u;
inline constexpr std::uint32_t kGoolUpdateObjects = exe::Gool_UpdateObjects;
// Gool_ObjectHandleTraverseTreePreorder(list, visit, argument): Gool_UpdateObjects walks each of its eight lists with
// GOOL_UpdateObject(object, argument), which runs the object's logic and then its draw, Gool_ObjectTransform(object).
inline constexpr std::uint32_t kTraverseList = exe::Gool_ObjectHandleTraverseTreePreorder;
inline constexpr std::uint32_t kGoolUpdateObject = exe::GOOL_UpdateObject;
inline constexpr std::uint32_t kObjectTransform = exe::Gool_ObjectTransform;
// GOOL_InitObject(object, type, ...), which makes a free record a new object.
inline constexpr std::uint32_t kInitObject = exe::GOOL_InitObject;
inline constexpr std::uint32_t kGpuUpdate = exe::Gpu_Update;
// Gpu_Update's jal Audio_Update, after the fade overlay and the backdrop rectangles; DrawSync, the swap, the waits and
// DrawOTag follow.
inline constexpr std::uint32_t kAudioUpdateCall = exe::Gpu_Update + 0x1F0u;
inline constexpr std::uint32_t kGpuRResetOt = exe::Gpu_RResetOT;
// Gfx_TransformSvtx(frame, ot, object): Gool_ObjectTransform's draw of a vertex-animated model's one frame.
inline constexpr std::uint32_t kTransformSvtx = exe::Gfx_TransformSvtx;
// Gfx_TransformCvtx(frame, ot, object): the same for a vertex-coloured model's CVTX frame.
inline constexpr std::uint32_t kTransformCvtx = exe::Gfx_TransformCvtx;
// Gfx_UpdateMatrices, the section's first call; it reads the screen shake and steps it for the next tick.
inline constexpr std::uint32_t kUpdateMatrices = exe::Gfx_UpdateMatrices;
// g_cam_mat_dirty_flag, the screen shake: bits 8 and up offset the projection centre vertically, and each
// Gfx_UpdateMatrices flips the sign and takes one off the size.
inline constexpr std::uint32_t kScreenShake = exe::g_cam_mat_dirty_flag;
// Gpu_DrawOverlay(fade): the full-screen fade, 0 drawing nothing; Gpu_Update's three calls return here.
inline constexpr std::uint32_t kDrawOverlay = exe::Gpu_DrawOverlay;
inline constexpr std::array<std::uint32_t, 3> kFadeReturns{
    exe::Gpu_Update + 0xB8u, exe::Gpu_Update + 0xD0u, exe::Gpu_Update + 0xF4u};
// Pad_Update: the BIOS pad read, which GOOL_UpdateObject calls for the player before anything else; nothing reads its
// result back.
inline constexpr std::uint32_t kPadUpdate = exe::Pad_Update;

// g_ot_cur: the render buffer being built. Gpu_Update ends each frame by setting its primitive cursor (+0x78) to its
// base (+0x74) and clearing its 0x800-entry ordering table (+0x88), which it hands DrawOTag a frame later.
inline constexpr std::uint32_t kOtCur = exe::g_ot_cur;
inline constexpr std::uint32_t kPrimBase = 0x74u;
inline constexpr std::uint32_t kPrimCursor = 0x78u;
inline constexpr std::uint32_t kOrderingTable = 0x88u;
inline constexpr std::uint32_t kOrderingTableEntries = 0x800u;

// g_cur_lid_ro, the frame flags: GOOL_UpdateObject runs an object's code and physics only while bit 3 is set.
inline constexpr std::uint32_t kFrameFlags = exe::g_cur_lid_ro;
inline constexpr std::uint32_t kObjectLogic = 0x8u;
// Gpu_Update draws no backdrop rectangle: the scene covers the screen.
inline constexpr std::uint32_t kNoBackdrop = 0x80000u;

// g_cam_trans_x/y/z (24.8), then g_cam_rot_x/y/z (4096 a turn): what Gfx_UpdateMatrices builds the view from.
inline constexpr std::uint32_t kCamera = exe::g_cam_trans_x;

// gool_alloc.db0, the player's record, and gool_alloc.db4, the pool of 0x60 objects of 0x25C bytes; a record's first
// word is 1 while it is live (GOOL_InitObject) and 0 once killed.
inline constexpr std::uint32_t kPlayer = exe::g_player;
inline constexpr std::uint32_t kObjectPool = exe::g_objects;
inline constexpr std::uint32_t kObjectStride = 0x25Cu;
inline constexpr std::uint32_t kObjectCount = 0x60u;

// DispC data[35]: its state 13 (the bonus tokens just collected) blinks by adding this to x for three frames, which
// takes the token off the screen, and subtracting it for three (src/gool/DispC.gool loc_0222).
inline constexpr std::uint32_t kTokenBlinkStep = 0x12C00u;

// GoolObj: exec, then vectors.trans (+0x80), rot (+0x8C, 4096 a turn) and scale (+0x98), anim_seq and anim_frame.
namespace object {
inline constexpr std::uint32_t kExec = 0x20u;
inline constexpr std::uint32_t kState = 0x2Cu;
inline constexpr std::uint32_t kCreator = 0x70u;
inline constexpr std::uint32_t kTrans = 0x80u;
inline constexpr std::uint32_t kRot = 0x8Cu;
inline constexpr std::uint32_t kScale = 0x98u;
// target_rot: a pickup flying to its counter holds the place it flies to there.
inline constexpr std::uint32_t kTarget = 0xB0u;
// status-b, and its bit for a position in screen pixels (docs/notes/hud.md).
inline constexpr std::uint32_t kStatusB = 0xCCu;
inline constexpr std::uint32_t kOnScreen = 0x200u;
inline constexpr std::uint32_t kSubtype = 0xD4u;
// The tick the state began.
inline constexpr std::uint32_t kStateTime = 0x100u;
// The GOOL stack pointer. While the object's code waits, the word below it is its wait: ticks << 24 | the tick it
// began; the anim-frame ops (0x83, 0x84) push the ticks the frame they set is held for (src/main/gool/interpret.c).
inline constexpr std::uint32_t kStackPointer = 0xDCu;
inline constexpr std::uint32_t kWaitTicksShift = 24u;
inline constexpr std::uint32_t kAnimSeq = 0x108u;
inline constexpr std::uint32_t kAnimFrame = 0x10Cu;
// self, parent, next and children: the object tree the walk follows.
inline constexpr std::uint32_t kTreeLinks = 0x60u;
inline constexpr std::uint32_t kTreeLinkBytes = 0x10u;
inline constexpr std::uint32_t kParent = kTreeLinks + 0x4u;
} // namespace object

// An SVTX frame (Gte_RTransformSvtx): its vertex count, model (TGEO) id, origin (three words), box (six) and collision
// point (three), then per vertex x, y and z bytes (model position (byte + origin - 0x80) << 2) and three normal bytes.
// A CVTX frame (Gte_RTransformCvtx 0x80034B08) has the same layout with r, g and b colour bytes for the normals.
namespace svtx {
inline constexpr std::uint32_t kVertexCount = 0x00u;
inline constexpr std::uint32_t kModel = 0x04u;
inline constexpr std::uint32_t kOrigin = 0x08u;
inline constexpr std::uint32_t kVertices = 0x38u;
inline constexpr std::uint32_t kVertexBytes = 6u;
inline constexpr std::uint32_t kPositionBytes = 3u;
} // namespace svtx

} // namespace crash1::frame_facts
