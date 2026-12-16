#pragma once

#include "core.h"

#include <cstdint>
#include <span>
#include <vector>

namespace crash {

// Guest bytes below the stack pointer for the length of a native owner's guest calls, as a C local would take
// them: sp drops past the buffer and its own 16-byte argument area and is put back on destruction.
class GuestStackBuffer {
public:
  GuestStackBuffer(Core &core, std::uint32_t bytes) : core_(core), stack_(core.r[29]) {
    core.r[29] = (stack_ - bytes - 16u) & ~7u;
    address_ = core.r[29] + 16u;
  }
  ~GuestStackBuffer() {
    core_.r[29] = stack_;
  }
  GuestStackBuffer(const GuestStackBuffer &) = delete;
  GuestStackBuffer &operator=(const GuestStackBuffer &) = delete;

  [[nodiscard]] std::uint32_t address() const {
    return address_;
  }
  void write(std::span<const std::uint8_t> bytes) {
    for (std::size_t i = 0; i < bytes.size(); ++i) {
      core_.mem_w8(address_ + static_cast<std::uint32_t>(i), bytes[i]);
    }
  }
  [[nodiscard]] std::vector<std::uint8_t> read(std::uint32_t count) const {
    std::vector<std::uint8_t> bytes(count);
    for (std::uint32_t i = 0; i < count; ++i) {
      bytes[i] = core_.mem_r8(address_ + i);
    }
    return bytes;
  }

private:
  Core &core_;
  std::uint32_t stack_;
  std::uint32_t address_{};
};

} // namespace crash
