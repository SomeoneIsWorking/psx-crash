// controls.h — Crash 2's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the
// reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

namespace crash2 {

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

} // namespace crash2
