#include <gtest/gtest.h>

#include <array>
#include <string>
#include <vector>

#include "editloop3.hpp"
#include "expanded/core/menu_text.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/chr_pack.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/data/manbo_model.hpp"
#include "expanded/town/fishing.hpp"
#include "expanded/town/manbo.hpp"
#include "expanded/weapons/toan/mardan_eins.hpp"
#include "fish.hpp"
#include "fishing.hpp"
#include "itemdata.hpp"
#include "shop.hpp"

namespace {

namespace fish = expanded::fish;

constexpr int kEastHarbor = 3;
constexpr int kTries = 20000;

int Manbos(int spot, int time) {
    int manbos = 0;
    for (int i = 0; i < kTries; i++) {
        manbos += expanded::ManboFishKind(spot, fish::kBobo, time) == fish::kManbo;
    }
    return manbos;
}

} // namespace

TEST(Manbo, OneFishInTwentyAtEastHarborOnAnAfternoon) {
    expanded::SeedModRandom(1);
    EXPECT_NEAR(Manbos(kEastHarbor, ED_TIME_DAY) / static_cast<double>(kTries), 0.05, 0.006);
}

TEST(Manbo, NoneAtAnotherHourOrSpot) {
    expanded::SeedModRandom(1);
    for (int time : {ED_TIME_EVENING, ED_TIME_NIGHT, ED_TIME_MORNING}) {
        EXPECT_EQ(Manbos(kEastHarbor, time), 0) << time;
    }
    for (int spot : {0, 1, 2, 4, 5, 6, 7}) {
        EXPECT_EQ(Manbos(spot, ED_TIME_DAY), 0) << spot;
    }
}

TEST(Manbo, IsTheSizeOfABaronGarayanAndPaysFiftyToAHundred) {
    const FishInfo *manbo = GetFishInfo(fish::kManbo), *baron = GetFishInfo(fish::kBaronGarayan);
    ASSERT_NE(manbo, nullptr);
    EXPECT_EQ(manbo->min_size, baron->min_size);
    EXPECT_EQ(manbo->max_size, baron->max_size);
    EXPECT_EQ(FishPoints(*manbo, manbo->min_size), 50);
    EXPECT_EQ(FishPoints(*manbo, manbo->max_size), 100);
}

TEST(Manbo, GoesForTheGooeyPeachAndALittleForTheEvy) {
    for (int bait = 0; bait < FISH_FOOD_KIND_COUNT; bait++) {
        const int   item = esa_info[bait].item_no;
        const float liked = item == ITEM_GOOEY_PEACH ? 1.0f : item == ITEM_EVY ? 0.2f
                                                                               : 0.0f;
        EXPECT_EQ(expanded::ManboInfo().food_affinity[bait], liked) << item;
    }
}

TEST(Manbo, HasANameOfItsOwnAndNoKindFollowsIt) {
    EXPECT_EQ(GetFishMsgNo(fish::kManbo), expanded::kManboNameMessage);
    EXPECT_NE(expanded::InsertedName(expanded::kManboNameMessage), nullptr);
    EXPECT_EQ(expanded::InsertedName(GetFishMsgNo(fish::kBaronGarayan)), nullptr); // the disc's own
    EXPECT_EQ(GetFishMsgNo(fish::kKindCount), 0);
    EXPECT_EQ(GetFishInfo(fish::kKindCount), nullptr);
    EXPECT_EQ(GetFishFileName(fish::kKindCount), nullptr);
}

TEST(Manbo, IsAngledAndSummonedFromTheOnePack) {
    ASSERT_NE(GetFishFileName(fish::kManbo), nullptr);
    EXPECT_STREQ(GetFishFileName(fish::kManbo), expanded::kManboFile);
    EXPECT_EQ(expanded::FishSwimFile(GetFishFileName(fish::kManbo)), expanded::kManboFile);
    std::vector<expanded::DataBuild> builds = expanded::ManboBuilds();
    ASSERT_EQ(builds.size(), 1u);
    EXPECT_EQ(builds[0].target, expanded::kManboFile);
}

// The seven motions of an angling model, then the three swims; its model, weights and picture beside them.
TEST(Manbo, ItsPackHasEveryMotion) {
    const expanded::ChrPack pack = expanded::ChrPack::Parse(expanded::ManboPack());
    const std::string       cfg = expanded::ToText(pack.Require("info.cfg").Payload());
    int                     keys = 0;
    for (std::size_t at = cfg.find("KEY\t"); at != std::string::npos; at = cfg.find("KEY\t", at + 1)) {
        keys++;
    }
    EXPECT_EQ(keys, expanded::kSwimHover + 1);
    for (const char *part : {"f19a.mds", "f19a.mot", "f19a.bbp", "f19a.wgt", "f19a.img"}) {
        EXPECT_FALSE(pack.Require(part).Payload().empty()) << part;
    }
}

TEST(Manbo, EastHarborsWaterReachesWhereACastLands) {
    EXPECT_EQ(expanded::FishingRectReach(kEastHarbor), expanded::kEastHarborReach);
    for (int spot : {0, 1, 2, 4, 5}) {
        EXPECT_EQ(expanded::FishingRectReach(spot), 0.0f) << spot;
    }
}

TEST(Manbo, DriftsOnItsSideWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kManbo), 0.1f);
    for (int kind = 0; kind < fish::kKindCount; kind++) {
        EXPECT_EQ(expanded::FishDrifts(kind), kind == fish::kManbo) << kind;
    }
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kManbo, 30.0f), 100.0f / expanded::kFishPointsPerTime, 1e-4f);
}
