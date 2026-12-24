#include "runtime/warn_once.h"

#include <mutex>
#include <set>
#include <string>

namespace crash {

bool firstWarning(std::string_view message) {
  static std::mutex mutex;
  static std::set<std::string, std::less<>> said;
  const std::lock_guard lock(mutex);
  return said.emplace(message).second;
}

} // namespace crash
