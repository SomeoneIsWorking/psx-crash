#include "panel/level_file.h"

#include "disc_file.h"

#include <lucent/log.h>

#include <algorithm>
#include <optional>
#include <utility>

namespace crash {
namespace {

constexpr std::uint32_t kSectorBytes = 2048;
constexpr std::uint32_t kPageBytes = 0x10000;

// The NSD (crash-bandicoot-decomp docs/notes/level-files.md).
constexpr std::size_t kEntryCount = 0x404;
constexpr std::size_t kFirstPageSector = 0x418;
constexpr std::size_t kEntries = 0x520;
constexpr std::size_t kEntryBytes = 8; // page id, entry id

// An NSF page and the entries in it.
constexpr std::uint16_t kPageMagic = 0x1234;
constexpr std::uint16_t kTexturePage = 1;
constexpr std::size_t kPageType = 2;
constexpr std::size_t kPageEntryCount = 8;
constexpr std::size_t kPageOffsets = 0x10;
constexpr std::size_t kEntryIdAt = 4;
constexpr std::size_t kItemCount = 0xC;
constexpr std::size_t kItemOffsets = 0x10;

} // namespace

Bytes Bytes::from(std::size_t at, std::size_t length) const {
  const std::size_t start = std::min(at, bytes_.size());
  return Bytes(bytes_.subspan(start, std::min(length, bytes_.size() - start)));
}

LevelFile::LevelFile(psx::cd::Disc &disc, std::string path) : disc_(disc), path_(std::move(path)) {
  if (!psx::cd::readDiscFile(disc_, (path_ + ".NSD;1").c_str(), index_)) {
    complete_ = false;
    lucent::warn("panel", "the disc has no {}.NSD", path_);
  }
}

std::vector<EntryId> LevelFile::entries() const {
  const Bytes index(index_);
  const std::uint32_t count = std::min<std::uint32_t>(index.u32(kEntryCount), index.size() / kEntryBytes);
  std::vector<EntryId> ids;
  ids.reserve(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    ids.push_back(index.u32(kEntries + (i * kEntryBytes) + 4));
  }
  return ids;
}

Bytes LevelFile::missing(EntryId entry, const char *what) {
  if (complete_) {
    lucent::warn("panel", "{} has no {} {:08x}", path_, what, entry);
  }
  complete_ = false;
  return {};
}

Bytes LevelFile::page(EntryId entry) {
  const Bytes index(index_);
  const std::uint32_t count = std::min<std::uint32_t>(index.u32(kEntryCount), index.size() / kEntryBytes);
  std::optional<std::uint32_t> pageId;
  for (std::uint32_t i = 0; i < count && !pageId; ++i) {
    const std::size_t at = kEntries + (i * kEntryBytes);
    if (index.u32(at + 4) == entry) {
      pageId = index.u32(at);
    }
  }
  if (!pageId) {
    return {};
  }
  const std::uint32_t offset = (index.u32(kFirstPageSector) * kSectorBytes) + ((*pageId >> 1) * kPageBytes);
  const auto [found, added] = pages_.try_emplace(offset);
  if (added && !psx::cd::readDiscFileRange(disc_, (path_ + ".NSF;1").c_str(), offset, kPageBytes, found->second)) {
    return {};
  }
  const Bytes page(found->second);
  return page.u16(0) == kPageMagic ? page : Bytes();
}

Bytes LevelFile::find(EntryId entry) {
  const Bytes in = page(entry);
  const std::uint32_t entries = std::min<std::uint32_t>(in.u32(kPageEntryCount), in.size() / 4);
  for (std::uint32_t i = 0; i < entries && in.u16(kPageType) != kTexturePage; ++i) {
    const Bytes found = in.from(in.u32(kPageOffsets + (i * 4)));
    if (found.u32(kEntryIdAt) == entry) {
      return found;
    }
  }
  return {};
}

std::size_t LevelFile::itemCount(EntryId entry) {
  return find(entry).u32(kItemCount);
}

Bytes LevelFile::item(EntryId entry, std::size_t index) {
  const Bytes found = find(entry);
  const std::uint32_t start = found.u32(kItemOffsets + (index * 4));
  const std::uint32_t end = found.u32(kItemOffsets + (index * 4) + 4);
  return index < found.u32(kItemCount) && start <= end ? found.from(start, end - start) : missing(entry, "item of");
}

Bytes LevelFile::texturePage(EntryId entry) {
  const Bytes in = page(entry);
  return in.u16(kPageType) == kTexturePage ? in : missing(entry, "texture page");
}

} // namespace crash
