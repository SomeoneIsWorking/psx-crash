// screen_sprites.h — Crash 1's screen-wide sprites in the 16:9 margins. The haze of the rope bridges and the steam of
// the factories are translucent sprites an object holds in front of the camera, just wide enough for the 4:3 picture.
// Each one's texture continues past both side edges as its own mirror image, in the margins only.
#pragma once

class Core;

namespace crash1 {

class ScreenSprites {
public:
  static void registerOverride(Core &core);
};

} // namespace crash1
