#include "expanded/enemies/shrine_horde.hpp"

#include <array>
#include <cmath>

#include "dun/gameloop.hpp"
#include "expanded/data/dark_shrine.hpp"
#include "expanded/dungeon/shrine_floor.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/enemies/roster.hpp"
#include "mglib.hpp"
#include "monstorunit.hpp"
#include "npcharacter.hpp"
#include "texture.hpp"

namespace expanded {

namespace {

static_assert(kHordeDancers <= kFloorMonsters);

// Where the opening has each as the cloud rises over the urn, just before the genie: all round it, x and z from it.
constexpr std::array<std::array<float, 2>, kHordeDancers> kRing = {
    {{110.5f, -138.8f}, {155.3f, -93.6f}, {-47.4f, -167.2f}, {0.2f, -171.5f}, {54.9f, -167.6f}, {173.6f, -21.2f}, {-96.1f, -141.6f}, {6.9f, -119.8f}, {71.6f, -99.7f}, {-63.0f, -94.8f}, {110.5f, 151.6f}, {113.3f, -44.1f}, {-108.3f, -23.2f}, {-144.6f, -103.0f}, {160.6f, 46.9f}, {144.1f, 93.5f}, {-160.4f, -30.0f}, {-101.0f, 49.4f}, {82.1f, 96.4f}, {-75.4f, 99.2f}, {98.6f, 38.8f}, {43.8f, 150.7f}, {-44.0f, 148.8f}, {-162.6f, 48.4f}, {74.1f, 189.9f}, {65.3f, 258.7f}, {-97.0f, 164.5f}, {-23.9f, 181.1f}, {49.2f, 215.9f}, {17.0f, 182.9f}, {-80.5f, 206.1f}, {-62.4f, 260.5f}, {-41.1f, 219.4f}, {-130.8f, 113.1f}, {-0.5f, 255.6f}}
};
// The whole room: none waits for the party to come near.
constexpr float kWakeDistance = 2000.0f;

void StageHorde(int dungeon, int floor) {
    if (!IsShrineFloor(dungeon, floor) || ShrineBeaten()) {
        return;
    }
    FloorRosters rosters;
    rosters.front.Add(Monster::CURSE_DANCER, false);
    StageFloor(floor, rosters);
}

[[maybe_unused]] const bool kStager = (AddFloorStager(StageHorde, true), true);

bool crowd_shown = false;

} // namespace

void ShrineCrowdShow(bool shown) {
    crowd_shown = shown;
}

void ShrineCrowdDraw() {
    if (!crowd_shown || BtEventMode == 0 || NPCUnit[kCrowdCharacter].frame == nullptr) {
        return;
    }
    CNPCharacter &dancer = NPCUnit[kCrowdCharacter];
    TexManager.ReloadTexture(Vif1Packet, dancer.texture_block);
    for (const auto &[x, z] : kRing) {
        dancer.SetPosition(x, 0.0f, z);
        dancer.SetRotation(0.0f, std::atan2(-x, -z), 0.0f);
        MGDraw(dancer.frame);
    }
    dancer.SetPosition(0.0f, 0.0f, 0.0f);
}

void ShrineHordeSpawn() {
    BtLoadMonstor(0);
    CMonstorUnit &unit = *NowMonstorUnit;
    for (int i = 0; i < kHordeDancers; i++) {
        const auto [x, z] = kRing[static_cast<std::size_t>(i)];
        float at[4] = {x, 0.0f, z, 1.0f};
        unit.SetupViewMonstor(0, at, -1);
        const int slot = unit.current_monster;
        if (slot < 0) {
            return;
        }
        unit.chara[slot][0].SetRotation(0.0f, std::atan2(-x, -z), 0.0f);
        unit.monster[slot].clip_distance = kWakeDistance;
        unit.monster[slot].drops_items = 0; // the shrine closes on the last one's fall, and its chest has the clock's hands
    }
}

} // namespace expanded
