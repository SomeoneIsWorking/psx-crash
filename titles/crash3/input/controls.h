// controls.h — Crash 3's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the
// reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

namespace crash3 {

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

} // namespace crash3
