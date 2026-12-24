// controls.h — Crash 1's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the
// reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

#include <cstdint>

class Core;

namespace crash1 {

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();
// The buttons that mean something now, a bit for each by its place in the layout.
std::uint32_t touchButtonsShown(Core &core);

} // namespace crash1
