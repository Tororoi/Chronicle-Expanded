#pragma once

// Leaving the Dark Shrine as a dungeon floor is left. Its clock opens the dungeons' own window, the next floor or the way
// out, in the town; its menu's World Map is the dungeons' way out instead, free as from a floor with no monsters left; and
// no game is saved or loaded there.

namespace expanded {

// Whether the town in play is the shrine.
bool InShrine();

// The window's menu opened, and its loop, 0 until an answer is chosen: 1 the next floor, 2 the way out, which counts the
// floor after the shrine as reached.
void ShrineExitWindowOpen();
int  ShrineExitWindowLoop();

} // namespace expanded
