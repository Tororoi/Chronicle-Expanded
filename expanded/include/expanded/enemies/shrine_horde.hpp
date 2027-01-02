#pragma once

// The cult of the Dark Shrine's own floor (dungeon/shrine_floor.hpp): the opening's thirty-five dancers, Curse Dancers,
// in its ring round the urn, every one of them in play at once.

namespace expanded {

inline constexpr int kHordeDancers = 35;

// The dungeon script's command that sets them out.
void ShrineHordeSpawn();

// Its scene's command: the event's dancing character (kCrowdCharacter) drawn at each of their places, as the opening
// draws them, while shown.
inline constexpr int kCrowdCharacter = 2;
void                 ShrineCrowdShow(bool shown);
void                 ShrineCrowdDraw();

} // namespace expanded
