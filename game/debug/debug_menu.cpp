#include "debug/debug_menu.h"

#include "core.h"
#include "frame/frame_driver.h"
#include "frame/scene_warp.h"
#include "game.h"
#include "runtime/runtime.h"
#include "runtime/session.h"
#include "runtime/title_facts.h"

#include <lucent/log.h>

#include <vector>

namespace crash {
namespace {

std::string loopNotRunning(Core &core) {
  const auto *driver = core.game->frameDriverIf<FrameDriver>();
  return driver != nullptr && driver->warpAllowed() ? std::string()
                                                    : "a warp is legal only once the game loop is running";
}

std::string noFlight(Core &core) {
  return titleFacts(core).cameraFlight ? loopNotRunning(core) : "this title's camera paths are not measured";
}

} // namespace

DebugMenu::DebugMenu() {
  warp({
      .levels = {"scene"},
      .places =
          [](Core &core) {
            std::vector<psx::game::WarpPlace> scenes;
            const auto *driver = core.game->frameDriverIf<FrameDriver>();
            if (driver == nullptr || !driver->warpAllowed()) {
              return scenes;
            }
            const SceneTable &table = driver->program().sceneTable;
            for (std::uint32_t scene = 0; scene < table.rows; ++scene) {
              if (!SceneWarp::hasScene(core, table, scene)) {
                continue;
              }
              scenes.push_back({
                  .name = lucent::format("scene 0x{:02X}", scene),
                  .arrive =
                      [scene](Core &core) {
                        return core.game->frameDriverAs<FrameDriver>().armWarp(core, scene);
                      },
              });
            }
            return scenes;
          },
      .refusal = loopNotRunning,
  });
  verb({
      .name = "spawn",
      .summary = "re-enter the current level at one of its spawn points",
      .params = {psx::game::DebugParam::integer("point", 0, 0xFF)},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = call.core.game->frameDriverAs<FrameDriver>().armSpawn(call.core, call.values.u32(0));
          },
      .refusal = loopNotRunning,
  });
  verb({
      .name = "zones",
      .summary = "the level's zones and how many camera paths each has",
      .params = {},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = session(call.core).cameraFlight.list(call.core);
          },
      .refusal = noFlight,
  });
  verb({
      .name = "fly",
      .summary = "hold the camera at a node of a camera path; the zone's number in `zones`, or none to give it back",
      .params = {psx::game::DebugParam::integer("zone", 0, 0xFFF).orAbsent(),
                 psx::game::DebugParam::integer("path", 0, 0xFF).orAbsent(),
                 psx::game::DebugParam::integer("node", 0, 0xFFF).orAbsent()},
      .run =
          [](const psx::game::DebugCall &call) {
            CameraFlight &flight = session(call.core).cameraFlight;
            if (!call.values.has(0)) {
              flight.stop();
              call.reply = "ok: the camera is the game's";
              return;
            }
            call.reply = flight.arm(call.core, call.values.u32(0), call.values.u32(1), call.values.u32(2));
          },
      .refusal = noFlight,
  });
  verb({
      .name = "autosave",
      .summary = "autosave now through the title's own save routine",
      .params = {},
      .run =
          [](const psx::game::DebugCall &call) {
            call.reply = session(call.core).armAutosave();
          },
      .refusal = loopNotRunning,
  });
}

} // namespace crash
