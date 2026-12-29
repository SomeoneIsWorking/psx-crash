// title_art.h — Crash 3's title screen as a still picture, made from its disc for the title selection.
#pragma once

#include "art_scene.h"

#include <optional>

namespace psx::cd {
class Disc;
} // namespace psx::cd

namespace crash3 {

std::optional<psx::present::ArtScene> titleArt(psx::cd::Disc &disc);

} // namespace crash3
