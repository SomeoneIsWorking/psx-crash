#include "panel/strip_model.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace crash {
namespace {

// The model entry's items.
enum Item : std::size_t { kHeader, kStrips, kColours, kTextures, kAnimatedTextures, kPacking };
constexpr float kScaleOne = 4096.0f;
constexpr std::size_t kPageList = 0xC;
constexpr std::size_t kTextureBytes = 12;
constexpr std::uint32_t kStripsEnd = 0xFFFFFFFFu;

// A strip word.
constexpr std::uint32_t kNewStrip = 1u << 31;
constexpr std::uint32_t kFan = 1u << 30;
constexpr std::uint32_t kOtherSide = 1u << 29;
constexpr std::uint32_t kOneSided = 1u << 28;
constexpr std::uint32_t kKeptColour = 1u << 27;
constexpr std::uint32_t kKeptVertex = 1u << 26;
constexpr std::uint32_t kAnimated = 1u << 8;
constexpr std::uint32_t kTextureIndex = 0xFF;

// A texture record's texpage word: the GP0 bits, then the page's place in the header's list.
constexpr std::uint16_t kTexPageBits = 0x1E3;
constexpr int kPageIndexShift = 10;
constexpr int kBlendShift = 5;
constexpr int kOpaque = 3;

// The strips keep vertices and colours in one table of words, a vertex at every second.
constexpr std::size_t kKeptWords = 512;

class StripReader {
public:
  StripReader(LevelFile &level, const StripFormat &format, EntryId model, EntryId animation, std::size_t frame);
  Mesh read();

private:
  struct Corner {
    std::array<float, 3> at{};
    std::uint32_t colour = 0;
  };

  std::uint32_t next();
  int bits(int width);
  std::array<std::uint8_t, 3> packedPlace();
  Corner corner(std::uint32_t word);
  std::uint32_t colour(std::uint32_t index, bool kept) const;
  void add(const std::array<Corner, 3> &corners, std::uint32_t word);

  Bytes header_;
  Bytes strips_;
  Bytes colours_;
  Bytes textures_;
  Bytes animated_;
  Bytes packing_; // empty for a model whose frames store whole bytes
  Bytes frame_;
  Bytes data_;
  int step_;
  std::size_t strip_ = 1; // the next word of the strips
  std::size_t place_ = 0; // the next vertex's packing word
  std::size_t bit_ = 0;   // the next bit, or byte, of the frame
  std::array<std::uint8_t, 3> last_{};
  std::array<std::array<float, 3>, kKeptWords / 2> keptPlaces_{};
  std::array<std::uint32_t, kKeptWords> keptColours_{};
  Mesh mesh_;
};

StripReader::StripReader(
    LevelFile &level, const StripFormat &format, EntryId model, EntryId animation, std::size_t frame)
    : header_(level.item(model, kHeader)), strips_(level.item(model, kStrips)), colours_(level.item(model, kColours)),
      textures_(level.item(model, kTextures)), animated_(level.item(model, kAnimatedTextures)),
      frame_(level.item(animation, frame)), data_(frame_.from(frame_.u32(format.dataOffset))), step_(format.step) {
  if (level.itemCount(model) > kPacking) {
    packing_ = level.item(model, kPacking);
  }
  const std::size_t kept = std::min<std::size_t>(strips_.u32(0), kKeptWords);
  for (std::size_t i = 0; i < kept; ++i) {
    keptColours_[i] = colours_.u32(i * 4);
  }
}

std::uint32_t StripReader::next() {
  const std::size_t at = strip_++ * 4;
  return at < strips_.size() ? strips_.u32(at) : kStripsEnd;
}

// A signed field of the frame's bit stream: little-endian words, each from its top bit.
int StripReader::bits(int width) {
  int value = 0;
  for (int i = 0; i < width; ++i, ++bit_) {
    const std::uint32_t word = data_.u32((bit_ / 32) * 4);
    value = (value << 1) | static_cast<int>((word >> (31 - (bit_ % 32))) & 1);
  }
  return value - (((value >> (width - 1)) & 1) << width);
}

// The vertex's bytes x, z, y: stored whole, or each as a difference as wide as its packing word says.
std::array<std::uint8_t, 3> StripReader::packedPlace() {
  if (packing_.size() == 0) {
    const std::array<std::uint8_t, 3> place{data_.u8(bit_), data_.u8(bit_ + 1), data_.u8(bit_ + 2)};
    bit_ += 3;
    return place;
  }
  constexpr int kWholeByte = 8;
  const std::uint32_t word = packing_.u32(place_++ * 4);
  const auto axis = [&](std::uint8_t &last, int widthShift, int always) {
    const int width = static_cast<int>((word >> widthShift) & 7) + 1;
    const int read = bits(width);
    last = static_cast<std::uint8_t>(width == kWholeByte ? read : read + always + last);
  };
  axis(last_[0], 6, (static_cast<std::int32_t>(word) >> 25) * 2);
  axis(last_[2], 3, static_cast<std::int8_t>(word >> 17));
  axis(last_[1], 0, static_cast<std::int8_t>(word >> 9));
  return last_;
}

std::uint32_t StripReader::colour(std::uint32_t index, bool kept) const {
  return kept ? keptColours_[index] : colours_.u32(index * 4);
}

StripReader::Corner StripReader::corner(std::uint32_t word) {
  const std::size_t slot = (word >> 16) & 0xFF;
  if ((word & kKeptVertex) == 0) {
    const std::array<std::uint8_t, 3> place = packedPlace();
    // The frame's origin; the scale is the model's.
    const auto axis = [&](std::uint8_t byte, std::size_t at) {
      const int whole = (byte * step_) + frame_.s16(at * 2);
      const int even = at == 2 ? whole : whole & ~1; // x and y share a GTE word and lose their lowest bit
      return static_cast<float>(even) * static_cast<float>(header_.s32(at * 4)) / kScaleOne;
    };
    keptPlaces_[slot] = {axis(place[0], 0), axis(place[2], 1), axis(place[1], 2)};
  }
  return {.at = keptPlaces_[slot], .colour = colour((word >> 9) & 0x7F, (word & kKeptColour) != 0)};
}

void StripReader::add(const std::array<Corner, 3> &corners, std::uint32_t word) {
  MeshPolygon polygon;
  for (std::size_t i = 0; i < corners.size(); ++i) {
    const std::uint32_t colour = corners[i].colour;
    polygon.corners[i].at = corners[i].at;
    polygon.corners[i].colour = {static_cast<std::uint8_t>(colour),
                                 static_cast<std::uint8_t>(colour >> 8),
                                 static_cast<std::uint8_t>(colour >> 16)};
  }
  if ((word & kOneSided) != 0) {
    polygon.facing = (word & kOtherSide) != 0 ? Facing::CounterClockwise : Facing::Clockwise;
  }
  std::uint32_t texture = word & kTextureIndex;
  if ((word & kAnimated) != 0) {
    // The first record, and a phase added to the frame counter under a mask.
    const std::uint32_t animated = animated_.u32(texture * 4);
    texture = (animated + ((animated >> 19) & (animated >> 12) & 0x7F)) & 0x7FF;
  }
  if (texture != 0) {
    const Bytes record = textures_.from((texture - 1) * kTextureBytes, kTextureBytes);
    const std::uint16_t texPage = record.u16(6);
    polygon.page = header_.u32(kPageList + (static_cast<std::size_t>(texPage >> kPageIndexShift) * 4));
    polygon.texPage = texPage & kTexPageBits;
    polygon.clut = record.u16(2);
    polygon.blended = ((texPage >> kBlendShift) & 3) != kOpaque;
    constexpr std::array<std::size_t, 3> kTexels{0, 4, 8};
    for (std::size_t i = 0; i < kTexels.size(); ++i) {
      polygon.corners[i].u = record.u8(kTexels[i]);
      polygon.corners[i].v = record.u8(kTexels[i] + 1);
    }
  }
  mesh_.push_back(polygon);
}

Mesh StripReader::read() {
  std::uint32_t word = next();
  std::array<Corner, 3> corners;
  while (word != kStripsEnd) {
    if ((word & kNewStrip) != 0) {
      corners[0] = corner(word);
      corners[1] = corner(next());
      corners[2] = corner(next());
    } else {
      if ((word & kFan) != 0) {
        corners[1] = corners[0];
      }
      corners = {corners[1], corners[2], corner(word)};
    }
    add(corners, word);
    word = next();
    // Words with nothing above bit 15 only change the last two corners' colours.
    for (; (word >> 16) == 0; word = next()) {
      corners[0].colour = corners[1].colour = colour((word >> 9) & 0x7F, (word & 1) != 0);
      corners[2].colour = colour((word >> 2) & 0x7F, (word & 2) != 0);
    }
  }
  return std::move(mesh_);
}

} // namespace

Mesh readStripModel(LevelFile &level, const StripFormat &format, EntryId model, EntryId animation, std::size_t frame) {
  return StripReader(level, format, model, animation, frame).read();
}

} // namespace crash
