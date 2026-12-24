#pragma once

#include <cstdint>

class Core;
class Game;

namespace crash {

struct FrontEndFacts;

// GoolObject (crash2-decomp include/game/object.h, the same in Crash 3): its entry at 0xC, its state at 0x1C; the
// object that spawned it at 0x50, which Gool_OpSpawn stores.
inline constexpr std::uint32_t kObjectEntry = 0x0Cu;
inline constexpr std::uint32_t kObjectState = 0x1Cu;
inline constexpr std::uint32_t kObjectSpawner = 0x50u;

// A resident GOOL entry: its EID at 4, its items' addresses from 0x10 (code 1, animations 5).
inline constexpr std::uint32_t kEntryEid = 0x4u;
inline constexpr std::uint32_t kCodeItem = 1u;
inline constexpr std::uint32_t kAnimsItem = 5u;

std::uint32_t entryItem(Core &core, std::uint32_t entry, std::uint32_t item);
// The resident entry of `eid`, 0 while its page is not in memory.
std::uint32_t residentEntry(Core &core, const FrontEndFacts &facts, std::uint32_t eid);

// The Obj_Spawn owner of the title scene's and the save screens' objects, each spawned from the entry of its
// executable: TitOC's go to the logo skip and the menu, GamOC's (the scene requests) and the menu rows to the menu,
// with their first argument, and CardC's to the save screens.
class TitleObjects {
public:
  static void registerOverrides(Game &game, const FrontEndFacts &facts);

private:
  static void spawn(Core *core);
};

} // namespace crash
