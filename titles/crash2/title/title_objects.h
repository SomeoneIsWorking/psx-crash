#pragma once

#include <cstdint>

class Core;
class Game;

// Crash 2's title objects (crash2-decomp include/game/object.h): the GOOL objects of the title scene, each spawned by
// Obj_Spawn from the entry of its executable, TitOC (the logos, flyby and menu) and GamOC (the scene requests).
namespace crash2::title {

inline constexpr std::uint32_t kObjSpawn = 0x80019800u;  // Obj_Spawn(parent, type, subtype, argc, argv, forced)
inline constexpr std::uint32_t kLookupEid = 0x80014B44u; // Nsf_LookupEid(eid): the NSD record, entry or page tag
inline constexpr std::uint32_t kTitOC = 0x6E93B94Du;
inline constexpr std::uint32_t kGamOC = 0x5452D94Du;
inline constexpr std::uint32_t kDispCType = 4u; // DispC, whose subtype 19 draws a menu row
inline constexpr std::uint32_t kMenuRowSubtype = 19u;

// GoolObject: its entry at 0xC, its subtype at 0xB4, GOOL register anim-counter at 0xE4 (a menu's row << 8); the
// object that spawned it at 0x50, which Gool_OpSpawn stores.
inline constexpr std::uint32_t kObjectEntry = 0x0Cu;
inline constexpr std::uint32_t kObjectSpawner = 0x50u;
inline constexpr std::uint32_t kObjectSubtype = 0xB4u;
inline constexpr std::uint32_t kObjectRow = 0xE4u;

// A resident GOOL entry: its EID at 4, its items' addresses from 0x10 (code 1, animations 5).
inline constexpr std::uint32_t kEntryEid = 0x4u;
inline constexpr std::uint32_t kCodeItem = 1u;
inline constexpr std::uint32_t kAnimsItem = 5u;

std::uint32_t entryItem(Core &core, std::uint32_t entry, std::uint32_t item);
// The resident entry of `eid`, 0 while its page is not in memory.
std::uint32_t residentEntry(Core &core, std::uint32_t eid);

// The Obj_Spawn owner: each title object it spawns goes to the logo skip and the menu, with its first argument.
class TitleObjects {
public:
  static void registerOverrides(Game &game);

private:
  static void spawn(Core *core);
};

} // namespace crash2::title
