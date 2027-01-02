#pragma once

// The models of the fish Expanded adds (resources/manbo.chr, opah.chr, flapflap.chr, pupfish.chr, ika.chr, tuna.chr, moonray.chr and skeletongarayan.chr, made in Blender): each a fish pack of the
// game's kind with the seven motions every angling model has (KEYs 0 to 6) and the three swims of fish_swims.hpp (7 to 9),
// written to the data as it is, but for the Flap Flap's
// eyes. Includes no game header, so dcdata can build with it.

#include <span>
#include <vector>

#include "expanded/data/bytes.hpp"
#include "expanded/data/data_build.hpp"

namespace expanded {

// Where they are written, beside the other fish's swims.
inline constexpr const char *kManboFile = "expanded/fish/f19a.chr";
inline constexpr const char *kOpahFile = "expanded/fish/f20a.chr";
inline constexpr const char *kFlapFlapFile = "expanded/fish/f21a.chr";
inline constexpr const char *kPupfishFile = "expanded/fish/f23a.chr";
inline constexpr const char *kIkaFile = "expanded/fish/f25a.chr";
inline constexpr const char *kTunaFile = "expanded/fish/f26a.chr";
inline constexpr const char *kMoonRayFile = "expanded/fish/f29a.chr";
// The Skeleton Garayan is a Mardan Garayan's bones on the living fish's joints: its swims are the Mardan's, built here
// (fish_swims.hpp). Its fins are one see-through sheet each, cut out by their picture's alpha (its skin's __a40).
inline constexpr const char *kSkeletonGarayanFile = "expanded/fish/f31a.chr";

// The Flap Flap has the Hamahama's eyes (kHamahamaModel's sheet): its own sheet leaves the ball blank, out to the
// brightest of its white ring, and the last kEyeColours of its colours free, and the disc's texels go in one for one,
// half a turn round. Throws when either is not such a pack, or the eye has more colours than that.
inline constexpr const char *kHamahamaModel = "chara/f14a.chr";
inline constexpr int         kEyeColours = 80;

Bytes WithHamahamaEye(std::span<const unsigned char> flap_flap, std::span<const unsigned char> hamahama);

std::vector<DataBuild> AddedFishBuilds();

} // namespace expanded
