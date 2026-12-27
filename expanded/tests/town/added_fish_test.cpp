#include <gtest/gtest.h>

#include <iterator>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "editloop3.hpp"
#include "expanded/core/menu_text.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/added_fish_models.hpp"
#include "expanded/data/chr_pack.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/town/added_fish.hpp"
#include "expanded/town/baits.hpp"
#include "expanded/town/fishing.hpp"
#include "expanded/weapons/toan/mardan_eins.hpp"
#include "fish.hpp"
#include "fishing.hpp"
#include "itemdata.hpp"
#include "shop.hpp"

namespace {

namespace fish = expanded::fish;

constexpr int kEastHarbor = 3, kYellowDrops = 7;
constexpr int kTries = 20000;

// How many of kTries fish loaded at the spot at that time are kind.
int Loaded(int kind, int spot, int time) {
    int loaded = 0;
    for (int i = 0; i < kTries; i++) {
        loaded += expanded::AddedFishKind(spot, fish::kBobo, time) == kind;
    }
    return loaded;
}

double Share(int kind, int spot, int time) {
    return Loaded(kind, spot, time) / static_cast<double>(kTries);
}

// kind likes item so much and no other bait, the game's or Expanded's.
void ExpectLikes(int kind, const std::map<int, float> &likes) {
    const FishInfo &info = *GetFishInfo(kind);
    for (int item : {ITEM_FRUIT_OF_EDEN, ITEM_CHEESE}) {
        EXPECT_EQ(expanded::BaitAffinity(info, expanded::ExtraBaitType(item)), likes.contains(item) ? likes.at(item) : 0.0f) << item;
    }
    for (int bait = 0; bait < FISH_FOOD_KIND_COUNT; bait++) {
        const int item = esa_info[bait].item_no;
        EXPECT_EQ(expanded::BaitAffinity(info, bait), likes.contains(item) ? likes.at(item) : 0.0f) << item;
    }
}

} // namespace

TEST(AddedFish, EachComesAtItsSpotAndTimeAlone) {
    expanded::SeedModRandom(1);
    EXPECT_NEAR(Share(fish::kManbo, kEastHarbor, ED_TIME_DAY), 0.05, 0.006);
    EXPECT_NEAR(Share(fish::kOpah, kYellowDrops, ED_TIME_NIGHT), 0.10, 0.008);
    for (const expanded::AddedFish &added : expanded::AddedFishes()) {
        for (int spot = 0; spot <= 8; spot++) {
            for (int time : {ED_TIME_DAY, ED_TIME_EVENING, ED_TIME_NIGHT, ED_TIME_MORNING}) {
                if (spot != added.spot || time != added.time) {
                    EXPECT_EQ(Loaded(added.kind, spot, time), 0) << added.name << " " << spot << " " << time;
                }
            }
        }
    }
}

TEST(AddedFish, TheManboIsTheSizeOfABaronGarayanAndPaysFiftyToAHundred) {
    const FishInfo *manbo = GetFishInfo(fish::kManbo), *baron = GetFishInfo(fish::kBaronGarayan);
    ASSERT_NE(manbo, nullptr);
    EXPECT_EQ(manbo->min_size, baron->min_size);
    EXPECT_EQ(manbo->max_size, baron->max_size);
    EXPECT_EQ(FishPoints(*manbo, manbo->min_size), 50);
    EXPECT_EQ(FishPoints(*manbo, manbo->max_size), 100);
}

TEST(AddedFish, TheOpahIsAHundredToTwoHundredAndPaysFortyToEighty) {
    const FishInfo *opah = GetFishInfo(fish::kOpah);
    ASSERT_NE(opah, nullptr);
    EXPECT_EQ(opah->min_size, 10.0f); // tens of cm
    EXPECT_EQ(opah->max_size, 20.0f);
    EXPECT_EQ(FishPoints(*opah, opah->min_size), 40);
    EXPECT_EQ(FishPoints(*opah, opah->max_size), 80);
}

TEST(AddedFish, TheBaitsTheyLike) {
    ExpectLikes(fish::kManbo, {
                                  {ITEM_GOOEY_PEACH, 1.0f},
                                  {ITEM_EVY,         0.2f}
    });
    ExpectLikes(fish::kOpah, {
                                 {ITEM_THROBBING_CHERRY, 1.0f},
                                 {ITEM_CHEESE,           0.5f}
    });
}

TEST(AddedFish, HaveNamesOfTheirOwnAndNoKindFollowsThem) {
    std::set<int> messages;
    for (const expanded::AddedFish &added : expanded::AddedFishes()) {
        EXPECT_EQ(GetFishMsgNo(added.kind), added.name_message);
        EXPECT_NE(expanded::InsertedName(added.name_message), nullptr) << added.name;
        EXPECT_TRUE(messages.insert(added.name_message).second) << added.name;
    }
    EXPECT_EQ(std::ssize(messages), fish::kKindCount - fish::kFirstAdded);
    EXPECT_EQ(expanded::InsertedName(GetFishMsgNo(fish::kBaronGarayan)), nullptr); // the disc's own
    EXPECT_EQ(GetFishMsgNo(fish::kKindCount), 0);
    EXPECT_EQ(GetFishInfo(fish::kKindCount), nullptr);
    EXPECT_EQ(GetFishFileName(fish::kKindCount), nullptr);
}

// Angled and summoned from the one pack: the seven motions of an angling model, then the three swims; its model, weights
// and picture beside them.
TEST(AddedFish, EachPackHasEveryMotion) {
    std::vector<expanded::DataBuild> builds = expanded::AddedFishBuilds();
    ASSERT_EQ(builds.size(), expanded::AddedFishes().size());
    for (std::size_t i = 0; i < builds.size(); i++) {
        const expanded::AddedFish &added = expanded::AddedFishes()[i];
        ASSERT_NE(GetFishFileName(added.kind), nullptr);
        EXPECT_STREQ(GetFishFileName(added.kind), added.file);
        EXPECT_EQ(expanded::FishSwimFile(GetFishFileName(added.kind)), added.file);
        EXPECT_EQ(builds[i].target, added.file);

        const expanded::ChrPack pack = expanded::ChrPack::Parse(builds[i].build([](std::string_view) { return expanded::Bytes(); }));
        const std::string       cfg = expanded::ToText(pack.Require("info.cfg").Payload());
        int                     keys = 0;
        for (std::size_t at = cfg.find("KEY\t"); at != std::string::npos; at = cfg.find("KEY\t", at + 1)) {
            keys++;
        }
        EXPECT_EQ(keys, expanded::kSwimHover + 1) << added.name;
        const std::string code = std::string(added.file).substr(std::string(added.file).find_last_of('/') + 1, 4);
        for (const char *part : {".mds", ".mot", ".bbp", ".wgt", ".img"}) {
            EXPECT_FALSE(pack.Require(code + part).Payload().empty()) << code << part;
        }
    }
}

TEST(AddedFish, EastHarborsWaterReachesWhereACastLands) {
    EXPECT_EQ(expanded::FishingRectReach(kEastHarbor), expanded::kEastHarborReach);
    for (int spot : {0, 1, 2, 4, 5}) {
        EXPECT_EQ(expanded::FishingRectReach(spot), 0.0f) << spot;
    }
}

TEST(AddedFish, TheManboDriftsOnItsSideWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kManbo), 0.1f);
    for (int kind = 0; kind < fish::kKindCount; kind++) {
        EXPECT_EQ(expanded::FishDrifts(kind), kind == fish::kManbo) << kind;
    }
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kManbo, 30.0f), 100.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, TheOpahSwimsAtOneAndAHalfTimesThePaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kOpah), 1.5f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kOpah, 20.0f), 80.0f / expanded::kFishPointsPerTime, 1e-4f);
}
