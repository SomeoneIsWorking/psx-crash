#include "crash1/save/save_screens.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "gool/text_change.h"
#include "gool/word_patch.h"

#include <array>
#include <cstdint>
#include <lucent/log.h>

namespace crash1 {
namespace {

using crash::PatchState;
using crash::TextChange;
using crash::WordPatch;

// GoolObj: the executable at 0x20, tp (the state's trans code) at 0xE8, field-7 (register 0x47), the list's place.
// The executable's items: code 0x14, anims 0x24.
constexpr std::uint32_t kObjectExecutable = 0x20u;
constexpr std::uint32_t kObjectTrans = 0xE8u;
constexpr std::uint32_t kObjectPlace = 0x17Cu;
constexpr std::uint32_t kCodeItem = 0x14u;
constexpr std::uint32_t kAnimsItem = 0x24u;

// The trans code of state 7 (the load list), 24 (the save list) and 25 (OVERWRITE IT?), bytes into the code.
constexpr std::uint32_t kLoadList = 0x521u * 4u;
constexpr std::uint32_t kSaveList = 0x8E3u * 4u;
constexpr std::uint32_t kOverwrite = 0x95Du * 4u;

// CardC's requests 8 and 13 (state 1) and 9 (state 2, no new card): (change-state state_28) -> state_17, the list.
constexpr std::array<WordPatch, 3> kStraightToList{{
    {0x3AFu * 4u, 0x8249401Cu, 0x82494011u},
    {0x3BEu * 4u, 0x8257C01Cu, 0x8257C011u},
    {0x3C5u * 4u, 0x8249401Cu, 0x82494011u},
}};

// The text animation at 0x8D0, its strings from +0xC. The questions about formatting and the card that never answers
// have no case on the port's card, which formats itself (psxport memcard); their words are changed with the rest.
constexpr std::uint32_t kStrings = 0x8D0u + 0xCu;
constexpr std::array<TextChange, 13> kWords{{
    {35u, "LOOKING FOR MEMORY CARD", ""},
    {36u, "INSERT MEMORY CARD", "SAVED GAMES CANNOT BE READ"},
    {37u, "CHECKING FORMAT", ""},
    {38u, "CARD IS NOT FORMATTED", "NO SAVED GAMES YET"},
    {39u, "READING CARD DIRECTORY", ""},
    {42u, "READING", "LOADING"},
    {43u, "AN ERROR OCCURRED", "SAVED GAME ERROR"},
    {50u, "NOT A FORMATTED MEMORY CARD", "NO SAVED GAMES YET"},
    {51u, "FORMAT CARD?", "PREPARE SAVED GAMES?"},
    {55u, "INSERT ANOTHER CARD", "NO PLACE FOR SAVED GAMES"},
    {56u, "FORMATTING", "PREPARING"},
    {60u, "THAT SLOT IS ALREADY IN USE", "THAT SLOT HAS A SAVED GAME"},
    {74u, "~c0~sx800~^~sx400~~c1 MEMORY CARD", "~c0~sx800~^~sx400~~c1 SAVED GAMES"},
}};

// GOOL globals 82..96, one word a place of the card: 1 used, 8 a save of this game.
constexpr std::uint32_t kPlaces = exe::g_card_slot_valid_flags;
constexpr std::uint32_t kPlaceCount = 15u;
constexpr std::uint32_t kUsed = 1u;
constexpr std::uint32_t kThisGame = 8u;

// The game names its saves by a number that counts up and lists them by name, so its last one was made last.
std::uint32_t lastSave(Core &core) {
  for (std::uint32_t place = kPlaceCount; place-- > 0u;) {
    if ((core.mem_r32(kPlaces + place * 4u) & (kUsed | kThisGame)) == (kUsed | kThisGame)) {
      return place;
    }
  }
  return 0u;
}

std::uint32_t firstFree(Core &core) {
  for (std::uint32_t place = 0; place < kPlaceCount; ++place) {
    if ((core.mem_r32(kPlaces + place * 4u) & kUsed) == 0u) {
      return place;
    }
  }
  return 0u;
}

} // namespace

void SaveScreens::opened(Core &core, std::uint32_t screen) {
  const std::uint32_t entry = core.mem_r32(screen + kObjectExecutable);
  const std::uint32_t code = core.mem_r32(entry + kCodeItem);
  const PatchState codeState = patchState(core, code, kStraightToList);
  const PatchState words = codeState == PatchState::Other
                               ? PatchState::Other
                               : changeText(core, core.mem_r32(entry + kAnimsItem) + kStrings, kWords);
  if (words == PatchState::Other) {
    lucent::error("crash1-saves", "the executable at 0x{:08X} is not CardC; its screens stay retail's", entry);
    return;
  }
  if (codeState == PatchState::Original) {
    writePatch(core, code, kStraightToList, true);
  }
  screen_ = screen;
  executable_ = entry;
  trans_ = 0;
}

void SaveScreens::frameStart(Core &core) {
  if (screen_ == 0u) {
    return;
  }
  if (core.mem_r32(screen_ + kObjectExecutable) != executable_) {
    screen_ = 0;
    return;
  }
  const std::uint32_t trans = core.mem_r32(screen_ + kObjectTrans);
  const std::uint32_t code = core.mem_r32(executable_ + kCodeItem);
  if (trans != trans_) {
    if (trans == code + kLoadList) {
      core.mem_w32(screen_ + kObjectPlace, lastSave(core));
    } else if (trans == code + kSaveList) {
      core.mem_w32(screen_ + kObjectPlace, trans_ == code + kOverwrite ? place_ : firstFree(core));
    }
    trans_ = trans;
  }
  place_ = core.mem_r32(screen_ + kObjectPlace);
}

} // namespace crash1
