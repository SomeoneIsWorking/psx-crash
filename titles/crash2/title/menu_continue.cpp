#include "crash2/title/menu_continue.h"

#include "core.h"
#include "crash2/save/game_save.h"
#include "crash2/title/title_objects.h"
#include "gool/word_patch.h"
#include "guest_call.h"
#include "runtime/guest_stack_buffer.h"

#include <lucent/log.h>

#include <array>
#include <cstdlib>
#include <utility>

namespace crash2 {
namespace {

using namespace title;
using crash::GuestStackBuffer;
using crash::PatchState;
using crash::WordPatch;

constexpr std::uint32_t kMenuSubtype = 1u;
constexpr std::uint32_t kRequestSubtype = 1u;
constexpr std::uint32_t kContinueRequest = 256u;
constexpr std::uint32_t kNewGameRow = 256u;

// TitOC's code words (index * 4), as gool_lisp.py reads TitOC.gool, and their change.
constexpr std::array<WordPatch, 14> kMenuCode{{
    // State 30's Start: (push fp[3]) (bnez tos ..) (push2 null 512) (spawn 62 1 1 1) (bra ..) (equ 256 fp[3]) ->
    // (equ -256 fp[3]) (beqz tos +1) (store-global 1536 4352) (add 256 fp[3]) (spawn 62 1 1 1) (bra loc_069D).
    {0x68Eu * 4, 0x11B03E1Fu, 0x049FFB03u},
    {0x68Fu * 4, 0x3317C003u, 0x3427C001u},
    {0x690u * 4, 0x16BE0802u, 0x20806811u},
    {0x691u * 4, 0x3F13E041u, 0x00801B03u},
    {0x692u * 4, 0x3209400Au, 0x3F13E041u},
    {0x693u * 4, 0x04801B03u, 0x32094009u},
    {0x6A9u * 4, 0x11802E3Du, 0x11803E3Du}, // trans: (move 512 path-radius) -> 768, three rows
    {0x6D8u * 4, 0x04801B03u, 0x09803B03u}, // Start's (equ 256 fp[3]) -> (lt fp[3] 768): every row
    {0x6E7u * 4, 0x04802E29u, 0x048FFE29u}, // the unused third row's language cycle: row 512 -> 65280, none
    {0x712u * 4, 0x11864E29u, 0x119FFE29u}, // the idle timeout's (move 25600 anim-counter) -> -256
    {0x716u * 4, 0x16E1F800u, 0x16E1F801u}, // loc_0715: NEW GAME's row 0 -> 256
    {0x718u * 4, 0x16800800u, 0x168009F0u}, // its offset 0 -> -4096
    {0x71Bu * 4, 0x16E1F801u, 0x16E1F802u}, // LOAD GAME's row 256 -> 512
    {0x71Du * 4, 0x168009F0u, 0x168009E0u}, // its offset -4096 -> -8192
}};
// GamOC's text animation at 0x298 (its load-anim 42496), ">" "CONTINUE?" "YES" "NO": its font word (Gfx_DrawObjectText,
// words into the drawing DispC's animations) -> the menu text's 0xF8, and "UE?\0" -> "UE \0".
constexpr std::uint32_t kContinueText = 0x298u;
constexpr std::uint32_t kContinueFrame = 256u;
constexpr std::array<WordPatch, 2> kMenuText{{
    {kContinueText + 0x8u, 0x00000054u, 0x000000F8u},
    {kContinueText + 0x14u, 0x003F4555u, 0x00204555u},
}};

void requireState(PatchState state, const char *item, std::uint32_t base) {
  if (state == PatchState::Other) {
    lucent::error("crash2-continue", "the {} at 0x{:08X} is not the title menu's", item, base);
    std::abort();
  }
}

} // namespace

void MenuContinue::titleSpawned(Core &core, std::uint32_t object, std::uint32_t subtype) {
  if (subtype != kMenuSubtype) {
    return;
  }
  const std::uint32_t code = entryItem(core, core.mem_r32(object + kObjectEntry), kCodeItem);
  const std::uint32_t gamoc = GameSave::newest(core) ? residentEntry(core, kGamOC) : 0u;
  if (gamoc != 0u) {
    open(core, object, code, entryItem(core, gamoc, kAnimsItem));
    return;
  }
  // A resident TitOC can still hold the change from an earlier menu; this one opens before its code runs.
  if (patchState(core, code, kMenuCode) == PatchState::Patched) {
    writePatch(core, code, kMenuCode, false);
  }
}

void MenuContinue::open(Core &core, std::uint32_t menu, std::uint32_t code, std::uint32_t anims) {
  const PatchState codeState = patchState(core, code, kMenuCode);
  const PatchState textState = patchState(core, anims, kMenuText);
  requireState(codeState, "TitOC code", code);
  requireState(textState, "GamOC animations", anims);
  if (codeState == PatchState::Original) {
    writePatch(core, code, kMenuCode, true);
  }
  if (textState == PatchState::Original) {
    writePatch(core, anims, kMenuText, true);
  }
  menu_ = menu;
  anims_ = anims;
  chosen_ = false;
  lucent::info("crash2-continue", "the title menu opens on CONTINUE");
}

void MenuContinue::rowSpawned(Core &core, std::uint32_t parent, std::uint32_t row) {
  if (parent != menu_ || menu_ == 0u || row != kNewGameRow) {
    return;
  }
  // CONTINUE's row as loc_0715 spawns the others: row, text, frame, x and y offsets, mode. Obj_Spawn's fifth and
  // sixth arguments (the argument list, forced) sit in the caller's argument area, the list after them.
  const std::array<std::uint32_t, 6> arguments{0u, anims_ + kContinueText, kContinueFrame, 0u, 0u, 0u};
  GuestStackBuffer area(core, 8u + static_cast<std::uint32_t>(arguments.size() * 4));
  const std::uint32_t list = area.address() + 8u;
  core.mem_w32(area.address(), list);
  core.mem_w32(area.address() + 4u, 1u);
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    core.mem_w32(list + static_cast<std::uint32_t>(i * 4), arguments[i]);
  }
  const std::uint32_t object = psx::cpu::callGuestNowResult(core,
                                                            "crash2::MenuContinue::rowSpawned",
                                                            kObjSpawn,
                                                            menu_,
                                                            kDispCType,
                                                            kMenuRowSubtype,
                                                            static_cast<std::uint32_t>(arguments.size()));
  if ((object >> 28) != 0x8u) {
    lucent::warn("crash2-continue", "no object was free for CONTINUE's row");
    return;
  }
  core.mem_w32(object + kObjectSpawner, menu_);
}

void MenuContinue::requestSpawned(Core &core, std::uint32_t subtype, std::uint32_t request) {
  if (subtype != kRequestSubtype || anims_ == 0u) {
    return;
  }
  chosen_ = request == kContinueRequest;
  if (patchState(core, anims_, kMenuText) == PatchState::Patched) {
    writePatch(core, anims_, kMenuText, false);
  }
  anims_ = 0;
  menu_ = 0;
  lucent::info("crash2-continue", "the menu asks for {}", request);
}

bool MenuContinue::takeChosen() {
  return std::exchange(chosen_, false);
}

} // namespace crash2
