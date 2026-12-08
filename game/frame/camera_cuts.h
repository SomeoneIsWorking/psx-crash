// camera_cuts.h — a Crash camera that jumps, declared to crash::FrameCut: Crash 2's and 3's Cam_Update prepared cut to
// another zone's path once its go byte is set and its zone walk, and each title's checkpoint restore (Crash 1
// Level_Restart, Crash 2 and 3 Sys_LoadCheckpoint), which puts the camera on the restored path in the tick it runs
// (crash2-decomp docs/notes/camera-cuts.md, crash3-decomp docs/notes/frame-loop.md, Camera modes).
#pragma once

#include <cstdint>
#include <optional>

class Core;

namespace crash {

struct CameraCutFacts {
  // Cam_Update's prepared cut mode handler and the go byte Cam_Update clears and its messages set; Crash 1 has none.
  struct PreparedCut {
    std::uint32_t handler;
    std::uint32_t go;
  };
  std::optional<PreparedCut> preparedCut;
  std::optional<std::uint32_t> zoneWalk;
  std::uint32_t loadCheckpoint;
};

class CameraCuts {
public:
  explicit CameraCuts(const CameraCutFacts &facts) : facts_(facts) {}

  static void registerOverrides(Core &core, const CameraCutFacts &facts);

private:
  static void preparedCutOverride(Core *core);
  static void zoneWalkOverride(Core *core);
  static void loadCheckpointOverride(Core *core);

  CameraCutFacts facts_;
};

} // namespace crash
