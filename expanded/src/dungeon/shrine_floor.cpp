#include "dungeon.h"

#include <algorithm>
#include <array>
#include <iterator>

#include "expanded/dungeon/shrine_floor.hpp"
#include "localize/localize.hpp"
#include "savedata.hpp"
#include "userstatus.hpp"

namespace expanded {

namespace {

constexpr s32 kNoAtla = -1; // a floor's empty place

// The floors over the shrine, the nearest first.
constexpr std::array<int, 4> kFloorsOver = {16, 15, 14, 13};

} // namespace

bool IsShrineFloor(int dungeon, int floor) {
    return dungeon == DUNGEON_GALLERY_OF_TIME && floor == kShrineFloor;
}

void ShrineAtlasMoved(CUserStatus &status) {
    auto       &floors = status.atra_grid[DUNGEON_GALLERY_OF_TIME];
    std::size_t next = 0;
    for (s32 &atla : floors[kShrineFloor]) {
        if (atla < 0) {
            continue; // an empty place, or one already collected
        }
        for (std::size_t tried = 0; tried < kFloorsOver.size(); tried++) {
            int   floor = kFloorsOver[next++ % kFloorsOver.size()];
            auto *place = std::ranges::find(floors[floor], kNoAtla);
            if (place == std::end(floors[floor])) {
                continue;
            }
            *place = atla;
            status.atra_registry[DUNGEON_GALLERY_OF_TIME][atla].floor = floor + 1;
            atla = kNoAtla;
            break;
        }
    }
}

namespace {

constexpr int kBeatenFlag = 3; // the town's script has 1 and 2

} // namespace

bool ShrineBeaten() {
    return SaveData->GetMapFlag(kShrineMap, kBeatenFlag) != 0;
}

void SetShrineBeaten() {
    SaveData->SetMapFlag(kShrineMap, kBeatenFlag, 1);
}

int AreaCard(int map) {
    constexpr int kDarkShrineCard = 400; // init_now_loading's mt301
    return map == kShrineMap ? kDarkShrineCard : map;
}

std::string ShrineFloorName() {
    return LocalizeText("area.mt301", "DARK SHRINE");
}

} // namespace expanded
