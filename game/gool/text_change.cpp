#include "gool/text_change.h"

#include "core.h"
#include "runtime/warn_once.h"

#include <algorithm>
#include <cstddef>
#include <lucent/log.h>
#include <string>
#include <vector>

namespace crash {
namespace {

// The longest string the walk reads before it takes the bytes for no text table.
constexpr std::size_t kLongestString = 0x80u;

std::string readString(Core &core, std::uint32_t address) {
  std::string text;
  while (text.size() < kLongestString) {
    const char byte = static_cast<char>(core.mem_r8(address + static_cast<std::uint32_t>(text.size())));
    if (byte == '\0') {
      break;
    }
    text.push_back(byte);
  }
  return text;
}

std::string_view withoutEndSpaces(std::string_view text) {
  const std::size_t last = text.find_last_not_of(' ');
  return text.substr(0, last == std::string_view::npos ? 0u : last + 1u);
}

} // namespace

PatchState changeText(Core &core, std::uint32_t strings, std::span<const TextChange> changes) {
  std::uint32_t start = strings;
  for (std::uint32_t index = 0; index < changes.front().index; ++index) {
    start += static_cast<std::uint32_t>(readString(core, start).size()) + 1u;
  }
  std::vector<std::string> table;
  std::uint32_t end = start;
  for (std::uint32_t index = changes.front().index; index <= changes.back().index; ++index) {
    table.push_back(readString(core, end));
    end += static_cast<std::uint32_t>(table.back().size()) + 1u;
  }
  const auto entry = [&](const TextChange &change) -> std::string & {
    return table[change.index - changes.front().index];
  };
  if (std::ranges::all_of(changes, [&](const TextChange &change) {
        return withoutEndSpaces(entry(change)) == withoutEndSpaces(change.changed);
      })) {
    return PatchState::Patched;
  }
  if (!std::ranges::all_of(changes, [&](const TextChange &change) {
        return entry(change) == change.original;
      })) {
    return PatchState::Other;
  }

  std::size_t held = 0;
  std::size_t needed = 0;
  for (const TextChange &change : changes) {
    held += change.original.size();
    needed += change.changed.size();
  }
  if (needed > held) {
    warnOnce("gool-text", "the changed strings need {} bytes, the table holds {}: it stays as it is", needed, held);
    return PatchState::Other;
  }
  std::size_t spare = held - needed;
  for (const TextChange &change : changes) {
    const std::size_t shorter =
        change.original.size() > change.changed.size() ? change.original.size() - change.changed.size() : 0u;
    const std::size_t spaces = std::min(spare, shorter);
    entry(change) = std::string(change.changed) + std::string(spaces, ' ');
    spare -= spaces;
  }
  std::uint32_t at = start;
  for (const std::string &text : table) {
    for (const char byte : text) {
      core.mem_w8(at++, static_cast<std::uint8_t>(byte));
    }
    core.mem_w8(at++, 0u);
  }
  return PatchState::Original;
}

} // namespace crash
