#pragma once

class Core;

namespace crash1 {

// Start leaves a boot logo at once. Each logo's GamOC object (subtypes 19, 17 and 14: states 12, 11 and 13) takes
// Start only after holding 60 frames (its trans block's data[178]); on the press it stores the next screen, which
// Title_Update fades to. Here the press the guest saw stores that same screen on the frame after it, whatever the
// hold: Sony presents to Universal, Universal to Naughty Dog, Naughty Dog to the main menu.
class LogoSkip {
public:
  // At a frame start, before the guest turn.
  static void frameStart(Core &core);
};

} // namespace crash1
