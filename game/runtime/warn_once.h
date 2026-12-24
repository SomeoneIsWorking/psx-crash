#pragma once

#include <lucent/log.h>

#include <string_view>
#include <utility>

namespace crash {

// Whether `message` is asked about for the first time in this process.
bool firstWarning(std::string_view message);

// One lucent::warn a message for the whole run: something did not match what was measured and the game goes on.
template <typename... Args>
void warnOnce(std::string_view tag, lucent::detail::FormatString<Args...> format, Args &&...args) {
  if (firstWarning({format.get().data(), format.get().size()})) {
    lucent::warn(tag, format, std::forward<Args>(args)...);
  }
}

} // namespace crash
