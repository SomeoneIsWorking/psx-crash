// replay_facts.h — where a Crash 2 or Crash 3 executable keeps what its draw replay runs and blends: the main loop's
// picture half and the end of frame's draws, the view, fade, object walk and queue entries, and the tracked records.
#pragma once

#include "replay/replay_tracks.h"

#include <array>
#include <cstdint>
#include <optional>

namespace crash {

// Crash 3's other order of the picture half, while g_FrameFlags has `flag` set (the vehicle levels): Obj_UpdateAll runs
// before the world, and an object's logic sends the camera message that runs Cam_Update and Gfx_UpdateView, so the
// world is drawn from the view that object made. `begin` is the block after the entry paging, `world` the return from
// Obj_UpdateAll.
struct ObjectsFirst {
  std::uint32_t flag;
  std::uint32_t begin;
  std::uint32_t world;
};

// Crash 3's GOOL op 0x51: a line between two vectors, linked into the ordering table while the script runs. The op's
// second Gool_OperandAddress call returns to `drawn` with the vectors' addresses in v1 and v0 and the object in s0, and
// the drawing goes back to the interpreter's loop at `done`.
struct ScriptLineFacts {
  std::uint32_t interpreter;
  std::uint32_t operandAddress;
  std::uint32_t drawn;
  std::uint32_t done;
  // Of the object: its colour vectors, whose first and last three halfwords are the line's ends.
  std::uint32_t colours;
};

struct WakeFacts {
  std::uint32_t points = 0; // kWords words
  std::uint32_t flags = 0;  // the scene's flags word, and the bit that draws it
  std::uint32_t flag = 0;
  static constexpr std::uint32_t kWords = 0x82u;
};

struct ReplayFacts {
  // Sys_MainLoop, and in it: the jal Gfx_UpdateView after Cam_Update (the picture half's first block) and the first
  // block past the Sys_BeforeDrawObjects call. The stretches before the object walk and before the end of frame stop
  // at a block start: Crash 2 at the Obj_UpdateAll argument load and at the jal of its end of frame (both return
  // addresses), Crash 3 at Obj_UpdateAll's and GpuUpdate's entries (its call sites follow branches inside a block).
  std::uint32_t mainLoop;
  std::uint32_t viewCall;
  std::uint32_t objectsStop;
  std::uint32_t drawObjects;
  std::uint32_t endFrameStop;
  // Sys_BeforeDrawObjects, the empty function called between the object walk and Gfx_DrawObjects: the sample point.
  std::uint32_t sampleStub;
  std::uint32_t objUpdateAll;
  // Gfx_ResetFrame(frame): the primitive cursor to its base, the object queue emptied.
  std::uint32_t resetFrame;
  // The end of frame (Crash 2 Gfx_EndFrame, Crash 3 GpuUpdate), its argument when it takes one, and the block where
  // its sound update and device tail begin.
  std::uint32_t endFrame;
  std::optional<std::uint32_t> endFrameArgument;
  std::uint32_t endFrameDeviceTail;
  std::optional<ObjectsFirst> objectsFirst;
  // g_BuildBuffer, and its GfxFrame's ordering table and object packet list head.
  std::uint32_t buildBuffer;
  std::uint32_t orderingTable;
  std::uint32_t orderingTableSlots;
  std::uint32_t packetHead;
  // The GfxFrame's word for its primitive buffer, and the least bytes that buffer has in any level.
  std::uint32_t primitives;
  std::uint32_t primitiveBytes;
  std::uint32_t paused;
  // g_FrameFlags: Obj_Update runs an object's logic only while `objectLogic` is set; `additiveFade` picks the fade's
  // blend.
  std::uint32_t frameFlags;
  std::uint32_t objectLogic;
  std::uint32_t additiveFade;
  // Gfx_UpdateView and what it steps while unpaused: the screen shake (24.8, its sign alternating as it decays) and,
  // when the title scrolls streaks there, their last and current scroll (two u16, a word, then the same three).
  std::uint32_t updateView;
  std::uint32_t screenShake;
  std::optional<std::uint32_t> streakScroll;
  // The wake's points in the vehicle levels on water, which are drawn before the objects' update moves them on.
  std::optional<WakeFacts> wake;
  // The scene's sixteen wave heights, stepped between the view and the world while unpaused.
  std::optional<std::uint32_t> waves;
  // The scripts' globals, which Gfx_UpdateView takes the lightning and other lights from.
  std::uint32_t globals;
  // Of those, the words naming the objects it lights a glow level from.
  std::array<std::uint32_t, 2> lamps{};
  // Gfx_DrawFade(level), which takes its draw mode and flat quad at the build buffer's primitive cursor.
  std::uint32_t drawFade;
  // Obj_ForEachList(fn, ...), Obj_Update (the function Obj_UpdateAll hands it) and Gfx_QueueObject(object, place).
  std::uint32_t objForEachList;
  std::uint32_t objUpdate;
  std::uint32_t queueObject;
  // The object's own clock for its textures' steps, which Gfx_QueueObject may read; an object updated later in the walk
  // can move it for the tick after.
  std::optional<std::uint32_t> textureClock;
  std::optional<ScriptLineFacts> scriptLines;
  TrackFacts tracks;
};

} // namespace crash
