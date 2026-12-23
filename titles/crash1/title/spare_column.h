// spare_column.h — the column of tiles past the right end of a Crash 1 title picture. Title_Update draws 33 columns of 16
// pixels so that a scrolled picture has no gap; one past the picture's width was never loaded and shows whatever its
// texture holds. In 4:3 it lies outside the screen; in a wide picture its tiles are left out of the walk.
#pragma once

class Core;

namespace crash1 {

class SpareColumn {
public:
  static void registerOverride(Core &core);
};

} // namespace crash1
