#include "frame/entrance_skip.h"

#include "core.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

#include <lucent/log.h>

namespace crash {
namespace {

constexpr std::uint32_t kEntrance = 0x400u;
constexpr std::uint32_t kArenaInPlace = 0x4300u;
constexpr std::uint32_t kCallFrame = 0x18u;
constexpr std::uint32_t kFifthArgument = 0x10u;

} // namespace

std::uint32_t EntranceSkip::heldSinceOpened(Core &core) {
  const std::uint32_t held = core.mem_r32(facts_.held) & facts_.buttons;
  const std::uint32_t level = core.mem_r32(facts_.levelId);
  if (level_ != level) {
    level_ = level;
    stale_ = held;
    if (held != 0u) {
      lucent::debug("crash-entrance", "level 0x{:X} opened with 0x{:X} held", level, held);
    }
  }
  stale_ &= held;
  return stale_;
}

void EntranceSkip::update(Core &core, std::uint32_t stale) const {
  const std::uint32_t held = core.mem_r32(facts_.held);
  core.mem_w32(facts_.held, held & ~stale);
  // A stop inside leaves the word for the pad's next read to fill.
  if (completeOriginal(core, facts_.cameraUpdate)) {
    core.mem_w32(facts_.held, held);
  }
}

bool EntranceSkip::lateEntrancePlays(Core &core) const {
  return facts_.lateArena && core.mem_r32(facts_.levelId) == facts_.lateArena->level &&
         (core.mem_r32(facts_.lateArena->sceneFlags) & kEntrance) != 0u;
}

void EntranceSkip::placeArena(Core &core) const {
  const std::uint32_t result = core.r[psx::cpu::kV0];
  // The fifth argument lies on the stack.
  core.r[psx::cpu::kSp] -= kCallFrame;
  core.mem_w32(core.r[psx::cpu::kSp] + kFifthArgument, 0u);
  (void)completeGuestCall(core, "crash::EntranceSkip", facts_.lateArena->broadcast, 0u, kArenaInPlace, 0u, 0u);
  core.r[psx::cpu::kSp] += kCallFrame;
  core.r[psx::cpu::kV0] = result;
  lucent::debug("crash-entrance", "the entrance has played out; its arena is put in place");
}

void EntranceSkip::cameraUpdate(Core *host) {
  Core &core = *host;
  EntranceSkip &owner = session(core).entranceSkip();
  if (core.writeRollback.armed()) {
    (void)psx::cpu::callOriginalOrPropagate(core, owner.facts_.cameraUpdate);
    return;
  }
  if (session(core).cameraFlight.hold(core)) {
    return;
  }
  owner.update(core, owner.heldSinceOpened(core));
}

void EntranceSkip::setupScene(Core *host) {
  Core &core = *host;
  const EntranceSkip &owner = session(core).entranceSkip();
  const std::uint32_t entry = owner.facts_.lateArena->setupScene;
  if (core.writeRollback.armed() || !owner.lateEntrancePlays(core)) {
    (void)psx::cpu::callOriginalOrPropagate(core, entry);
    return;
  }
  // The scene's flags follow the camera's node, and the objects run after this.
  if (completeOriginal(core, entry) && !owner.lateEntrancePlays(core)) {
    owner.placeArena(core);
  }
}

void EntranceSkip::registerOverrides(Core &core, const EntranceSkipFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.cameraUpdate, "crash::EntranceSkip::cameraUpdate", cameraUpdate);
  if (facts.lateArena) {
    psx::cpu::installNativeOverride(core, facts.lateArena->setupScene, "crash::EntranceSkip::setupScene", setupScene);
  }
}

} // namespace crash
