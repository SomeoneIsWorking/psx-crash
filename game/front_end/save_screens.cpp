#include "front_end/save_screens.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/title_objects.h"
#include "gool/text_change.h"

#include <array>
#include <cstdint>
#include <lucent/log.h>
#include <string>

namespace crash {
namespace {

// Text animation: its strings follow a 12-byte head.
constexpr std::uint32_t kTextHead = 0xCu;

// Messages of two or three lines, a string each. The questions about formatting and the card that is not there have
// no case on the port's card, which formats itself (psxport memcard); their words are changed with the rest.
constexpr std::array<TextChange, 19> kWords{{
    {31u, "MEMORY CARD", "SAVED GAMES"},
    {33u, "TRYING TO FORMAT.", "PREPARING SAVES."},
    {34u, "READING.", "LOADING."},
    {35u, "1 BLOCK IS REQUIRED TO", "THERE IS NO ROOM TO"},
    {37u, "NO BLOCKS ARE AVAILABLE.", "ALL PLACES ARE IN USE."},
    {38u, "WRITING.", "SAVING."},
    {43u, "MEMORY CARD IS NOT INSERTED", "SAVED GAMES"},
    {44u, "IN MEMORY CARD SLOT 1.", "CANNOT BE READ."},
    {45u, "PLEASE INSERT MEMORY CARD", "SAVED GAMES"},
    {46u, "INTO MEMORY CARD SLOT 1.", "STILL CANNOT BE READ."},
    {47u, "CHECKING FORMAT.", ""},
    {49u, "THE MEMORY CARD IS NOT", "THERE ARE NO"},
    {50u, "FORMATTED YET.", "SAVED GAMES."},
    {51u, "DO YOU WANT TO FORMAT IT?", "START SAVING GAMES?"},
    {54u, "FORMATTING MEMORY CARD.", "PREPARING SAVED GAMES."},
    {55u, "UNFORMATTING MEMORY CARD.", "ERASING ALL SAVED GAMES."},
    {56u, "READING MEMORY CARD DIRECTORY.", ""},
    {57u, "UPDATING MEMORY CARD.", "SAVING."},
    {62u, "UNFORMAT CARD", "ERASE ALL"},
}};

} // namespace

void SaveScreens::spawned(Core &core, const FrontEndFacts &facts, std::uint32_t entry) {
  const std::uint32_t code = entryItem(core, entry, kCodeItem);
  const PatchState codeState = patchState(core, code, facts.cardCode);
  if (codeState == PatchState::Patched) {
    return;
  }
  const std::uint32_t strings = entryItem(core, entry, kAnimsItem) + facts.cardText + kTextHead;
  if (codeState == PatchState::Other || changeText(core, strings, kWords) == PatchState::Other) {
    lucent::error(std::string(facts.tag) + "-saves",
                  "the executable at 0x{:08X} is not the hub's CardC; its screens stay retail's",
                  entry);
    return;
  }
  writePatch(core, code, facts.cardCode, true);
}

} // namespace crash
