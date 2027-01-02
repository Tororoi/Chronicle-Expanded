#include "dungeon.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>

#include "dungeonparts.hpp"
#include "expanded/dungeon/shrine_floor.hpp"
#include "test_support.hpp"

namespace {

using expanded::kShrineFloor;

constexpr int kFloors = 25;

class ShrineFloor : public ::testing::Test {
protected:
    expanded::test::TestSave save;
    CUserStatus             &status = save.status();

    void SetUp() override {
        saved = UserStatus;
        UserStatus = &status;
        for (auto &floor : status.atra_grid[DUNGEON_GALLERY_OF_TIME]) {
            std::ranges::fill(floor, -1);
        }
        BtAtraListMake(DUNGEON_GALLERY_OF_TIME);
    }

    void TearDown() override { UserStatus = saved; }

    s32 (&Floor(int floor))[8] { return status.atra_grid[DUNGEON_GALLERY_OF_TIME][floor]; }

    int Lying(int floor) {
        return static_cast<int>(std::ranges::count_if(Floor(floor), [](s32 atla) { return atla >= 0; }));
    }

    int Lying() {
        int all = 0;
        for (int floor = 0; floor < kFloors; floor++) {
            all += Lying(floor);
        }
        return all;
    }

    CUserStatus *saved = nullptr;
};

TEST_F(ShrineFloor, ItsAtlasLieOnTheFloorsOverIt) {
    std::array<s32, 8> there;
    std::ranges::copy(Floor(kShrineFloor), there.begin());
    int all = Lying();
    ASSERT_EQ(Lying(kShrineFloor), 4); // the retail list's

    expanded::ShrineAtlasMoved(status);

    EXPECT_EQ(Lying(kShrineFloor), 0);
    EXPECT_EQ(Lying(), all); // none lost
    for (s32 atla : there) {
        if (atla < 0) {
            continue;
        }
        int floor = status.atra_registry[DUNGEON_GALLERY_OF_TIME][atla].floor - 1;
        EXPECT_GE(floor, 13);
        EXPECT_LE(floor, 16);
        EXPECT_NE(std::ranges::find(Floor(floor), atla), std::end(Floor(floor)));
    }
}

// Entering again moves nothing more; an atla collected on the floor before it was the shrine stays collected.
TEST_F(ShrineFloor, MovesOnlyWhatIsLeft) {
    Floor(kShrineFloor)[0] = -3;
    expanded::ShrineAtlasMoved(status);
    EXPECT_EQ(Floor(kShrineFloor)[0], -3);
    int all = Lying(), over = Lying(16);
    expanded::ShrineAtlasMoved(status);
    EXPECT_EQ(Lying(), all);
    EXPECT_EQ(Lying(16), over);
}

// A floor with no place left is passed over.
TEST_F(ShrineFloor, AFullFloorIsPassedOver) {
    std::ranges::fill(Floor(16), -3);
    expanded::ShrineAtlasMoved(status);
    EXPECT_EQ(Lying(kShrineFloor), 0);
    EXPECT_EQ(Lying(16), 0);
}

TEST_F(ShrineFloor, KeepsAtlasOff) {
    EXPECT_EQ(AtlaMayLie(DUNGEON_GALLERY_OF_TIME, kShrineFloor + 1), 0);
    EXPECT_EQ(AtlaMayLie(DUNGEON_GALLERY_OF_TIME, kShrineFloor), 1);
    EXPECT_EQ(AtlaMayLie(DUNGEON_SHIPWRECK, kShrineFloor), 1);
}

TEST(ShrineFloorNames, TheCardAndTheListNameTheShrine) {
    EXPECT_EQ(expanded::AreaCard(expanded::kShrineMap), 400); // mt301
    EXPECT_EQ(expanded::AreaCard(0), 0);
    EXPECT_EQ(expanded::AreaCard(205), 205);
    EXPECT_EQ(expanded::ShrineFloorName(), "DARK SHRINE");
}

} // namespace
