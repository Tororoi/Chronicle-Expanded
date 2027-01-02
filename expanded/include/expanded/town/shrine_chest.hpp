#pragma once

// The chest of the Dark Shrine's town, which is opened as a dungeon's small chest is: the scene's own camera, the party
// member's pose, the castle's chest opening with its light, and the item growing out of it; and which then stands open, as
// theirs do. The town's script runs the scene (data/dark_shrine.hpp, kShrineChestLabel), so the town waits for it.

namespace dc::game {
struct ED_EVENT_PARAM;
} // namespace dc::game

namespace expanded {

// Hook: the town's chest model about to load, its pictures in: the castle's small one; null for the towns'.
unsigned int *ShrineChestModel();

// Hook: a town's chest opened (its item can be taken). Whether it is the shrine's: then its scene is ready, and the event
// to run is its script's.
bool ShrineChestPressed(const dc::game::ED_EVENT_PARAM &param);

// The script's command, each frame: 1 once the scene is over and its item in the bag.
int ShrineChestStep();

// Hook: the town draws its opening chest: the scene's models, and after it the chest standing open.
void ShrineChestDraw();

} // namespace expanded
