#pragma once

// The duel with the cult's leader on the Dark Shrine's own floor (data/dark_shrine.hpp): she ends the opening's dance,
// then leaps at the party after one of her dancers. Its fight is the Divine Beast Cave's unused one with two werewolves
// (dun/d02/event/d02eb02.chr), whose turns the two take on their own skeletons, camera and all. Includes no game
// header, so dcdata can build with it.

#include <string>
#include <vector>

#include "expanded/data/bytes.hpp"
#include "expanded/data/stb.hpp"

namespace expanded {

// Where the duel is fought: the party's place at its start, looking at the urn.
inline constexpr float kDuelZ = 430.0f;

// Its cast's pack, and the disc files it is built from.
inline constexpr const char    *kDuelFolder = "dun/d06/event/", *kDuelPack = "shrine_duel.chr";
const std::vector<std::string> &DuelSources();
Bytes                           BuildDuel(const std::vector<Bytes> &sources);

// The scene's commands, for the floor's script: the cast loaded, the dance, and the duel until it is won.
void DuelScene(stb::Writer &w);

} // namespace expanded
