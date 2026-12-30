// hud_facts.h — which GOOL objects of a title are its HUD, as the disc's executables place them (each title's decomp,
// docs/notes/hud.md): the elements that stand at the left or right of the 4:3 picture, the parts that follow one, and
// what flies to one.
#pragma once

#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>

namespace crash {

// A set of GOOL subtypes.
constexpr std::uint64_t subtypes(std::initializer_list<unsigned> list) {
  std::uint64_t set = 0;
  for (const unsigned subtype : list) {
    set |= std::uint64_t{1} << subtype;
  }
  return set;
}

struct HudFacts {
  // Where an object keeps its GOOL entry, its creator, the object it was spawned under, its state's index and start
  // tick, its subtype, its position and the position its code moves it to (three 24.8 words each; a HUD object's are
  // screen pixels from the centre, y up).
  std::uint32_t exec;
  std::uint32_t creator;
  std::uint32_t parent;
  std::uint32_t state;
  std::uint32_t stateTime;
  std::uint32_t subtype;
  std::uint32_t position;
  std::uint32_t target;

  // The subtypes of the GOOL entry `eid` that place themselves on the screen, and those placed from their creator.
  struct Element {
    std::uint32_t eid;
    std::uint64_t standing;
    std::uint64_t following;
  };
  std::span<const Element> elements;

  // A pickup on its way to the counter that is its creator: the entry `eid` in `state`.
  struct Pickup {
    std::uint32_t eid;
    std::uint32_t state;
  };
  Pickup pickup;

  // An element that flies from the world to its place at the right: on the screen once its projection byte is
  // `screenProjection`, there once its y is `restY`.
  struct Arrival {
    std::uint32_t eid;
    std::uint32_t subtype;
    std::uint32_t projection;
    std::uint8_t screenProjection;
    std::int32_t restY;
  };
  std::optional<Arrival> arrival;
};

} // namespace crash
