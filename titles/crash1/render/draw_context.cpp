#include "crash1/render/draw_context.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"

namespace crash1 {
namespace {

inline constexpr std::uint32_t kContext = exe::g_ot_cur;
inline constexpr std::uint32_t kLevel = exe::gp_pbak_mode;
inline constexpr std::uint32_t kPrimsBytes = 0x16000u;
inline constexpr std::uint32_t kPrimsBytes19 = 0x1E000u;
inline constexpr std::uint32_t kPrimsBytes38 = 0x1CC00u;

std::uint32_t primsBytes(Core &core) {
  switch (core.mem_r32(kLevel)) {
  case 0x19u:
    return kPrimsBytes19;
  case 0x38u:
    return kPrimsBytes38;
  default:
    return kPrimsBytes;
  }
}

} // namespace

DrawContext::DrawContext(Core &core) : core_(core), context_(core.mem_r32(kContext)) {
  end_ = core.mem_r32(context_ + kPrimsHead) + primsBytes(core);
}

std::uint32_t DrawContext::tail() const {
  return core_.mem_r32(tailWord());
}

psx::gpu::GuestPool DrawContext::pool() const {
  return {.root = ot(), .begin = core_.mem_r32(context_ + kPrimsHead), .end = end_, .cursor = tailWord()};
}

} // namespace crash1
