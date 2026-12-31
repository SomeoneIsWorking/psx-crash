// camera_flight.h — the `zones` and `fly` commands: the game's camera held at any node of any camera path of the level,
// bonus rounds and side paths included, to look at the picture's sides without playing there (issue 0091). The game's
// own path mover loads and draws what belongs to the place; the player stands still.
#pragma once

#include "panel/level_file.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class Core;

namespace crash {

struct CameraFlightFacts {
  std::uint32_t moveCamera;   // (zone, path, progress, flags)
  std::uint32_t updateObject; // (object, flag)
  std::uint32_t player;
  std::uint32_t openEntry;
  std::uint32_t closeEntry;
  std::uint32_t currentZone;
  std::uint32_t cameraPath;
  std::uint32_t cameraNode;
  std::uint32_t loadCheckpoint; // (checkpoint)
  std::uint32_t checkpoint;     // the level's own
};

class CameraFlight {
public:
  // The level's zones with the number of their camera paths.
  std::string list(Core &core);
  std::string arm(Core &core, std::uint32_t zone, std::uint32_t path, std::uint32_t node);
  void stop() {
    place_.reset();
  }
  // In place of a frame's camera update, whose owner asks: moves the camera to the armed place. False without one.
  bool hold(Core &core);

private:
  struct Path {
    EntryId zone;
    std::uint32_t index;
    bool operator==(const Path &) const = default;
  };
  // Where a path goes on: from its node to another path's first node or its last.
  struct Link {
    std::uint32_t node;
    std::size_t to; // of paths_
    bool toStart;
  };
  struct Track {
    Path path;
    std::vector<Link> links;
  };
  struct Place {
    std::size_t track;
    std::uint32_t node;
  };

  static void updateObject(Core *core);
  void readTracks(Core &core);
  [[nodiscard]] std::optional<std::size_t> trackOf(const Path &path) const;
  [[nodiscard]] std::optional<std::size_t> current(Core &core) const;
  // The links from one path to another, the fewest there are; empty without a way.
  [[nodiscard]] std::vector<Link> way(std::size_t from, std::size_t to) const;
  bool move(Core &core, std::size_t track, std::uint32_t node);
  // Along the path the camera is on, a few nodes; whether `node` is reached.
  std::optional<bool> moveAlong(Core &core, std::size_t track, std::uint32_t node);
  void restart(Core &core, const Place &place) const;

  std::vector<EntryId> zones_;
  std::vector<Track> tracks_;
  std::optional<std::uint32_t> level_; // whose zones they are
  std::optional<Place> place_;
  bool restart_ = false; // no way leads to place_
  bool frozen_ = false;  // updateObject is installed
};

} // namespace crash
