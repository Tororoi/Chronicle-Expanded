#pragma once

#include <array>

namespace expanded {

// Hook: FishingDrawCaughtFish: where a caught fish of kind hangs from the hook, in the hook's space (y up its shank, its point
// toward -x, the fish's back), its model drawn at scale. The game hangs each fish by its model's origin from the hook's eye, which
// puts the hook's bend 1.8 below that: inside a large fish's head, but out through the head of a small or a flat one. Those
// kinds hang by the mouth from the bend instead; the rest stay where the game has them, at the eye.
std::array<float, 2> FishOnHook(int kind, float scale);

} // namespace expanded
