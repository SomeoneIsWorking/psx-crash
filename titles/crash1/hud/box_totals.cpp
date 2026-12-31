#include "crash1/hud/box_totals.h"

#include "panel/level_file.h"

#include <cstddef>
#include <lucent/log.h>

namespace crash1 {
namespace {

constexpr std::size_t kCodeItem = 1;
constexpr std::size_t kWord = 4;
// The chain's words around a level's id and its total, both whole numbers of 256: (equ <id> fp[3]), a branch, and
// (move <total> field-5).
constexpr std::uint32_t kIsLevel = 0x04800B03u;
constexpr std::uint32_t kSetTotal = 0x11800E45u;
constexpr std::uint32_t kNumberMask = 0x000FF000u;
constexpr unsigned kNumberShift = 12;

} // namespace

std::uint32_t BoxTotals::of(psx::cd::Disc &disc, std::uint32_t level) {
  if (!read_) {
    read_ = true;
    read(disc);
  }
  const auto found = totals_.find(level);
  return found == totals_.end() ? 0u : found->second;
}

void BoxTotals::read(psx::cd::Disc &disc) {
  crash::LevelFile boxScreen(disc, "\\S2\\S000002D");
  const crash::Bytes code = boxScreen.item(crash::entryId("GamOC"), kCodeItem);
  for (std::size_t at = 0; at + 3 * kWord <= code.size(); at += kWord) {
    const std::uint32_t test = code.u32(at);
    const std::uint32_t set = code.u32(at + 2 * kWord);
    if ((test & ~kNumberMask) == kIsLevel && (set & ~kNumberMask) == kSetTotal) {
      totals_[(test & kNumberMask) >> kNumberShift] = (set & kNumberMask) >> kNumberShift;
    }
  }
  if (totals_.empty()) {
    lucent::warn("crash1-boxes", "the disc's box screen names no level: the box counter stays off");
    return;
  }
  lucent::info("crash1-boxes", "the disc's box screen names {} levels", totals_.size());
}

} // namespace crash1
