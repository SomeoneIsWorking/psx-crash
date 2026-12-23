#include "gool/spare_life.h"

#include "core.h"
#include "infinite_lives.h"

#include <lucent/log.h>

namespace crash {
namespace {

// The routine's words around the two that change: the count pushed (read-reg-indir self 0 field-1), and the lesser
// count stored back (move tos field-1).
constexpr std::uint32_t kPushCount = 0x1C300841u;
constexpr std::uint32_t kStoreCount = 0x11E1FE41u;
constexpr std::uint32_t kBranchWord = 4u;
constexpr std::uint32_t kTakeWord = 8u;
constexpr std::uint32_t kStoreWord = 12u;

// A branch's distance is its low ten bits: none goes on to the next word. An operation's left operand is bits 12 to 23,
// where 0x800 is the constant 0.
constexpr std::uint32_t kBranchDistance = 0x3FFu;
constexpr std::uint32_t kLeftOperand = 0xFFF000u;
constexpr std::uint32_t kZeroOperand = 0x800000u;

constexpr std::uint32_t kEntryCode = 0x14u;
constexpr std::uint32_t kEntryAfterCode = 0x18u;

constexpr std::uint32_t neverBranching(std::uint32_t branch) {
  return branch & ~kBranchDistance;
}

constexpr std::uint32_t takingNothing(std::uint32_t take) {
  return (take & ~kLeftOperand) | kZeroOperand;
}

bool inMainRam(std::uint32_t address) {
  return (address >> 24) == 0x80u && (address & 3u) == 0u;
}

} // namespace

bool SpareLife::holdsRoutine(Core &core, std::uint32_t at) const {
  if (core.mem_r32(at) != kPushCount || core.mem_r32(at + kStoreWord) != kStoreCount) {
    return false;
  }
  const std::uint32_t branch = core.mem_r32(at + kBranchWord);
  const std::uint32_t take = core.mem_r32(at + kTakeWord);
  return (branch == script_.noLifeLeft && take == script_.takeLife) ||
         (branch == neverBranching(script_.noLifeLeft) && take == takingNothing(script_.takeLife));
}

std::uint32_t SpareLife::find(Core &core, std::uint32_t entry) const {
  const std::uint32_t end = core.mem_r32(entry + kEntryAfterCode);
  for (std::uint32_t at = core.mem_r32(entry + kEntryCode); at + kStoreWord < end; at += 4u) {
    if (holdsRoutine(core, at)) {
      return at;
    }
  }
  return 0;
}

void SpareLife::frameStart(Core &core) {
  const std::uint32_t player = core.mem_r32(script_.player);
  const std::uint32_t entry =
      inMainRam(player) && core.mem_r32(player) == 1u ? core.mem_r32(player + script_.objectEntry) : 0u;
  if (!inMainRam(entry)) {
    return;
  }
  const std::uint32_t code = core.mem_r32(entry + kEntryCode);
  if (entry != entry_ || code != code_ || (routine_ != 0u && !holdsRoutine(core, routine_))) {
    entry_ = entry;
    code_ = code;
    routine_ = inMainRam(code) ? find(core, entry) : 0u;
    lucent::debug("spare-life", "the player's script at 0x{:08X} takes a life at 0x{:08X}", entry, routine_);
  }
  if (routine_ == 0u) {
    return;
  }
  const bool on = psx::game::infiniteLivesOn();
  const std::uint32_t take = on ? takingNothing(script_.takeLife) : script_.takeLife;
  if (core.mem_r32(routine_ + kTakeWord) != take) {
    core.mem_w32(routine_ + kBranchWord, on ? neverBranching(script_.noLifeLeft) : script_.noLifeLeft);
    core.mem_w32(routine_ + kTakeWord, take);
  }
}

} // namespace crash
