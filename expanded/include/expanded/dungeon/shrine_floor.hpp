#pragma once

#include <string>

#include "expanded/data/dark_shrine.hpp"

namespace dc::game {
class CUserStatus;
} // namespace dc::game

namespace expanded {

// The Gallery of Time's 18th floor is the Dark Shrine (data/dark_shrine.hpp): no dungeon floor, so nothing is put on it.

// Whether a dungeon's floor, counted from 0, is the shrine.
bool IsShrineFloor(int dungeon, int floor);

// Moves the atlas still lying on the shrine's floor to the four floors over it, one to each, where they are found as
// any of theirs. For a dungeon about to be entered: a list just made and one from a save made before are alike.
void ShrineAtlasMoved(dc::game::CUserStatus &status);

// Whether the shrine's miniboss is beaten, kept in the save as a flag of the shrine's map.
bool ShrineBeaten();
void SetShrineBeaten();

// The card a map's loading shows: the shrine's is the opening's (mt301); any other map's its own.
int AreaCard(int map);

// Its name on the floor-select board, where a boss floor has its own: as the card has it, in capitals.
std::string ShrineFloorName();

} // namespace expanded
