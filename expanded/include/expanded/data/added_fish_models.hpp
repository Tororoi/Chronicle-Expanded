#pragma once

// The models of the fish Expanded adds (resources/manbo.chr and opah.chr, made in Blender): each a fish pack of the
// game's kind with the seven motions every angling model has (KEYs 0 to 6) and the three swims of fish_swims.hpp (7 to 9),
// written to the data as it is. Includes no game header, so dcdata can build with it.

#include <vector>

#include "expanded/data/data_build.hpp"

namespace expanded {

// Where they are written, beside the other fish's swims.
inline constexpr const char *kManboFile = "expanded/fish/f19a.chr";
inline constexpr const char *kOpahFile = "expanded/fish/f20a.chr";

std::vector<DataBuild> AddedFishBuilds();

} // namespace expanded
