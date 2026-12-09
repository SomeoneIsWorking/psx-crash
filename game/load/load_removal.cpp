#include "load/load_removal.h"

#include "core.h"
#include "frame/scene_warp.h"

#include <config_var.h>
#include <enhancement_gate.h>

namespace crash {
namespace {

psx::config::Var<bool> cvLoadRemoval("PSXPORT_CRASH_LOAD_REMOVAL", true, psx::config::kRunOnly);
const psx::config::Registration kRegistration{cvLoadRemoval};

} // namespace

bool LoadRemoval::enabled() {
  return psx::config::enh(cvLoadRemoval);
}

void LoadRemoval::frameBegin(Core &core, const FrameProgram &program, bool resumed, bool firstFrame) {
  startScene_ = core.mem_r32(program.sceneIdAddress);
  pending_ = firstFrame || core.mem_r32(program.sceneRequestAddress) != SceneWarp::kNoRequest;
  resumed_ = resumed;
  seen_ = false;
}

bool LoadRemoval::loading(Core &core, const FrameProgram &program) {
  if (!enabled()) {
    return false;
  }
  seen_ = seen_ || pending_ || resumed_ || core.mem_r32(program.sceneIdAddress) != startScene_;
  return seen_;
}

} // namespace crash
