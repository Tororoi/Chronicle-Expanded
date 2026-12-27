#pragma once

// The Manbo's model (resources/manbo.chr, made in Blender): a fish pack of the game's kind with the seven motions every
// angling model has (KEYs 0 to 6) and the three swims of fish_swims.hpp (7 to 9), written to the data as it is. Includes
// no game header, so dcdata can build with it.

#include <span>
#include <vector>

#include "expanded/data/data_build.hpp"

namespace expanded {

// Where it is written, beside the other fish's swims.
inline constexpr const char *kManboFile = "expanded/fish/f19a.chr";

std::span<const unsigned char> ManboPack();

std::vector<DataBuild> ManboBuilds();

} // namespace expanded
