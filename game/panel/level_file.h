// level_file.h — one level's archive read straight from the disc: the NSD index, and of the NSF only the pages asked
// for.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace psx::cd {
class Disc;
} // namespace psx::cd

namespace crash {

// An entry's id: five letters of a 64-letter alphabet, as the games' own files name them.
using EntryId = std::uint32_t;

consteval EntryId entryId(const char (&name)[6]) {
  constexpr char kLetters[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_!";
  EntryId id = 0;
  for (int i = 0; i < 5; ++i) {
    std::uint32_t letter = 0;
    while (kLetters[letter] != name[i]) {
      ++letter;
    }
    id = (id << 6) | letter;
  }
  return (id << 1) | 1;
}

// Little-endian fields of a part of the archive; what lies past its end reads as 0.
class Bytes {
public:
  Bytes() = default;
  explicit Bytes(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

  std::size_t size() const {
    return bytes_.size();
  }
  std::uint8_t u8(std::size_t at) const {
    return at < bytes_.size() ? bytes_[at] : std::uint8_t{0};
  }
  std::uint16_t u16(std::size_t at) const {
    return static_cast<std::uint16_t>(u8(at) | (u8(at + 1) << 8));
  }
  std::uint32_t u32(std::size_t at) const {
    return u16(at) | (static_cast<std::uint32_t>(u16(at + 2)) << 16);
  }
  std::int16_t s16(std::size_t at) const {
    return static_cast<std::int16_t>(u16(at));
  }
  std::int32_t s32(std::size_t at) const {
    return static_cast<std::int32_t>(u32(at));
  }
  // From `at` on, `length` bytes or as many as there are.
  Bytes from(std::size_t at, std::size_t length = std::dynamic_extent) const;

private:
  std::span<const std::uint8_t> bytes_;
};

class LevelFile {
public:
  // `path` names the pair without its suffix: "\S1\S0000019". `disc` outlives this.
  LevelFile(psx::cd::Disc &disc, std::string path);

  // Item `index` of an entry, and a 256x128 halfword texture page. Empty, and `complete` false from then on, when the
  // archive does not have it.
  Bytes item(EntryId entry, std::size_t index);
  Bytes texturePage(EntryId page);
  // The ids of all its entries.
  std::vector<EntryId> entries() const;
  // How many items an entry has; 0 for one the archive does not have.
  std::size_t itemCount(EntryId entry);

  bool complete() const {
    return complete_;
  }

private:
  // The page an entry is in and, from its start on, the entry itself; empty when there is none.
  Bytes page(EntryId entry);
  Bytes find(EntryId entry);
  Bytes missing(EntryId entry, const char *what);

  psx::cd::Disc &disc_;
  std::string path_;
  std::vector<std::uint8_t> index_;
  std::map<std::uint32_t, std::vector<std::uint8_t>> pages_; // by offset in the NSF
  bool complete_ = true;
};

} // namespace crash
