// margin_clear.h — the sides of a wide picture where Crash 1 draws a frame without its backdrop. Gpu_Update clears the
// buffer before each picture unless the frame flags say that the scene covers the whole screen (the game over screen).
// Such a scene ends at the 4:3 edges, so what an object drew past them would stay: the sides are cleared to black.
#pragma once

class Core;

namespace crash1 {

// Adds the clear to the table being built, behind everything in it; nothing where the game clears the buffer itself.
void clearMargins(Core &core);

} // namespace crash1
