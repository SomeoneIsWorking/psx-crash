#include "audio/effect_voices.h"

#include "core.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/runtime.h"
#include "runtime/title_facts.h"
#include "spu_beetle.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

namespace crash {
namespace {

constexpr std::uint32_t kVoices = 24;
constexpr std::uint32_t kRecordBytes = 0x50;

// A record's words: its sound's number, counted up, its flags, and the byte of its importance.
constexpr std::uint32_t kNumber = 0x0;
constexpr std::uint32_t kFlags = 0x4;
constexpr std::uint32_t kImportance = 0x1D;
constexpr std::uint32_t kPlaying = 0x8;
// Its sample is still to come, or it is held back: no voice sounds for it yet.
constexpr std::uint32_t kNotStarted = 0x8010;

struct Busy {
  std::uint32_t voice;
  std::uint32_t importance;
  std::uint32_t number;
};

const EffectVoiceFacts &factsOf(Core &core) {
  return *titleFacts(core).effectVoices;
}

} // namespace

void EffectVoices::allocVoice(Core *host) {
  Core &core = *host;
  const EffectVoiceFacts &facts = factsOf(core);
  std::array<Busy, kVoices> storage{};
  std::size_t count = 0;
  bool free = core.writeRollback.armed();
  for (std::uint32_t voice = core.mem_r32(facts.firstVoice); voice < kVoices && !free; ++voice) {
    const std::uint32_t record = facts.records + voice * kRecordBytes;
    const std::uint32_t flags = core.mem_r32(record + kFlags);
    free = (flags & kPlaying) == 0u;
    if ((flags & kNotStarted) == 0u) {
      storage[count++] = {
          .voice = voice, .importance = core.mem_r8(record + kImportance), .number = core.mem_r32(record + kNumber)};
    }
  }
  if (!free) {
    // The least important first, of those the one that has played longest.
    const std::span<Busy> busy = std::span(storage).first(count);
    std::ranges::sort(busy, [](const Busy &a, const Busy &b) {
      return a.importance != b.importance ? a.importance < b.importance : a.number < b.number;
    });
    const auto moved = std::ranges::find_if(busy, [](const Busy &candidate) {
      return psx::audio::spu::keepPlaying(candidate.voice);
    });
    if (moved != busy.end()) {
      lucent::debug("crash-voices", "voice {} plays on beside the 24", moved->voice);
      core.r[psx::cpu::kV0] = moved->voice;
      return;
    }
  }
  (void)psx::cpu::callOriginalOrPropagate(core, facts.allocVoice);
}

void EffectVoices::closeLevel(Core *host) {
  Core &core = *host;
  if (!core.writeRollback.armed()) {
    psx::audio::spu::endKept();
  }
  (void)psx::cpu::callOriginalOrPropagate(core, factsOf(core).closeLevel);
}

void EffectVoices::registerOverrides(Core &core, const EffectVoiceFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.allocVoice, "crash::EffectVoices::allocVoice", allocVoice);
  psx::cpu::installNativeOverride(core, facts.closeLevel, "crash::EffectVoices::closeLevel", closeLevel);
}

} // namespace crash
