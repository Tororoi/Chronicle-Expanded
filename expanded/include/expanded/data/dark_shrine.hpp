#pragma once

// The Dark Shrine: the opening's summoning chamber (opdat's i01h12) as a town of its own, gedit/s52, which the disc has
// none of: its room, the cult's scaffold behind the urn, and the Gallery of Time's floor exit in its back wall.
// Includes no game header, so dcdata can build with it.

#include <span>
#include <string_view>
#include <vector>

#include "expanded/data/bytes.hpp"
#include "expanded/data/data_build.hpp"

namespace expanded {

inline constexpr std::string_view kShrineCode = "s52";
inline constexpr int              kShrineMap = 62; // MapNo

// The urn's liquid, the scaffold's boards behind it, and the scripts' labels: the sign's, and the floor exit's.
inline constexpr float kShrineLiquid = 85.2f, kShrineDeck = 86.5f;
inline constexpr int   kShrineSignLabel = 400, kShrineExitLabel = 401;

// The Gallery of Time as _MAP_JUMP counts it, the floor the exit leads to (19, counted from 0), and its item.
inline constexpr int kGalleryOfTimeJump = 206, kFloorAfterShrine = 18, kClockHands = 204;
// The castle's entrance (MapNo), where the way out of its floors leads.
inline constexpr int kCastleEntrance = 38;

// Its music, a set past the disc's own: what the cult dances to in this room in the opening.
inline constexpr int kShrineMusic = 160;

// The event script: the arrival through the carved door, the fishing scripts, and the floor exit.
Bytes ShrineScript(std::span<const unsigned char> any_town_script);

// The Gallery of Time's script, its floors made in label 100, with the shrine in place of floor 18: the party is taken
// there as floor 25 takes it to the Genie's hall.
inline constexpr int kShrineFloor = 17; // counted from 0
Bytes                WithShrineFloor(std::span<const unsigned char> gallery_script);

std::vector<DataBuild> DarkShrineBuilds();

} // namespace expanded
