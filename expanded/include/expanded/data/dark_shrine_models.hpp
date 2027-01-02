#pragma once

// The Dark Shrine's models and its solid ground, built from the disc: the room with the exit's mouth cut in its back
// wall, the cult's scaffold behind the urn with its ladder, and the Gallery of Time's floor exit. Includes no game
// header, so dcdata can build with it.

#include <array>
#include <set>
#include <span>
#include <string>
#include <vector>

#include "expanded/data/bytes.hpp"
#include "expanded/data/town_scene.hpp"

namespace expanded::shrine {

// The files the models come from: the room's (opdat's i01h12), the scenes of the scaffold's ladder (Matataki) and sign
// (Muska Lacka), and the Gallery of Time's pieces.
struct Sources {
    std::span<const unsigned char> room, matataki, muska_lacka, gallery;
};

// A model and the pictures it draws with.
struct Model {
    Bytes                 mds;
    std::set<std::string> pictures;
};

// The ladder's middle across the scaffold, and its feet's distance from the urn's axis; the scaffold is behind the urn.
inline constexpr float kLadderX = -12.2f, kLadderZ = -67.4f;
// Where the exit stands: the middle of its clock's wall, on the upper gallery.
inline constexpr std::array<float, 3> kExitAt = {0.0f, 100.0f, -580.0f};
// The flames on the scaffold: its candlestick's and two candles'.
inline constexpr std::array<std::array<float, 3>, 3> kScaffoldFlames = {
    {{19.3f, 98.7f, -62.4f}, {18.6f, 90.1f, -50.2f}, {-18.2f, 90.1f, -49.2f}}
};
// The middle of its clock's face, which the hands turn about.
inline constexpr std::array<float, 3> kClockFace = {0.0f, 133.0f, -578.16f};
// The frames the events name: the ladder's, and the clock's long and short hands.
inline constexpr const char *kLadderFrame = "hasigo", *kLongHand = "chousin", *kShortHand = "tansin";

Bytes Room(const Sources &sources);
Model Scaffold(const Sources &sources);
Model FloorExit(const Sources &sources);
// The castle's small chest, its lid a frame of its own on its hinge, which the town opens; and the picture of every chest.
Bytes                        Chest(const Sources &sources);
inline constexpr const char *kChestPicture = "d01t05";

// The ground a player meets; and the camera's: without the rails over the drops, the urn and what stands at it.
struct Ground {
    std::vector<scene::Triangle> player, camera;
};

Ground SolidGround();

} // namespace expanded::shrine
