#include <gtest/gtest.h>

#include <array>
#include <cstdlib>
#include <map>
#include <vector>

#include "editloop3.hpp"
#include "expanded/core/random.hpp"
#include "expanded/town/added_fish.hpp"
#include "expanded/town/fish_kinds.hpp"
#include "expanded/town/fishing.hpp"
#include "fish.hpp"
#include "fishing.hpp"
#include "itemdata.hpp"
#include "shop.hpp"

namespace {

constexpr int kFishKinds = 18;
constexpr int kSpots = 5;
constexpr int kEvy = 0; // esa_info's index of the Evy

// The kinds FishingLoadFish draws for each spot (Norune, Peanut Pond, the Matataki waterfall, East Harbor, Muska Lacka).
const std::array<std::vector<int>, kSpots> kRetailPools = {
    {{1, 2, 6, 7}, {1, 4, 9, 10}, {5, 17, 2, 4, 6}, {0, 3, 11, 12, 13}, {5, 17, 14, 15, 16}}
};

std::vector<int> Pool(int spot) {
    std::vector<int> pool;
    for (int kind : kRetailPools[spot]) {
        pool.push_back(expanded::PoolFish(spot, kind, ED_TIME_DAY));
    }
    return pool;
}

// The info LoadFish gives a fish of kind.
FishInfo Loaded(int kind) {
    FishInfo info = *GetFishInfo(kind);
    expanded::FishInfoLoaded(info, kind);
    return info;
}

// The bites in tries of BiteHook's roll for a fish of kind with bait (esa_info's index) at its mouth.
int Bites(int kind, int bait, int tries) {
    CFish fish;
    fish.info = Loaded(kind);
    fish.fish_kind = kind;
    float mouth[4] = {};
    fish.SetPosition(mouth);
    fish.SetFoodPos(bait, mouth, esa_info[bait].radius);
    int bites = 0;
    for (int i = 0; i < tries; i++) {
        bites += fish.BiteHook();
    }
    return bites;
}

} // namespace

TEST(FishPools, TheKindsAreTheirFish) {
    // GetFishMsgNo's system messages: 41 "Gobbler", 46 "Gummy", 47 "Niler", 31 "Piccoly".
    EXPECT_EQ(GetFishMsgNo(expanded::fish::kGobbler), 41);
    EXPECT_EQ(GetFishMsgNo(expanded::fish::kGummy), 46);
    EXPECT_EQ(GetFishMsgNo(expanded::fish::kNiler), 47);
    EXPECT_EQ(GetFishMsgNo(expanded::fish::kPiccoly), 31);
}

TEST(FishPools, TheMatatakiWaterfallHasNilersForGummies) {
    EXPECT_EQ(Pool(expanded::kMatatakiWaterfall), (std::vector<int>{5, 17, 2, 4, 7}));
}

TEST(FishPools, EastHarborHasGobblersForPiccolies) {
    EXPECT_EQ(Pool(expanded::kEastHarbor), (std::vector<int>{0, 3, 1, 12, 13}));
}

// In every hundred, with the Pupfish's ten; whichever normal fish the game drew.
TEST(FishPools, TheOasisHasGobblersPupfishAndDensAndHeelasByTheTimeOfDay) {
    namespace fish = expanded::fish;
    expanded::SeedModRandom(1);
    constexpr int                           kTries = 40000;
    const std::map<int, std::map<int, int>> kShares = {
        {ED_TIME_MORNING, {{fish::kGobbler, 30}, {fish::kDen, 30}, {fish::kHeela, 30}, {fish::kPupfish, 10}}},
        {ED_TIME_DAY,     {{fish::kGobbler, 30}, {fish::kDen, 20}, {fish::kHeela, 40}, {fish::kPupfish, 10}}},
        {ED_TIME_EVENING, {{fish::kGobbler, 30}, {fish::kDen, 30}, {fish::kHeela, 30}, {fish::kPupfish, 10}}},
        {ED_TIME_NIGHT,   {{fish::kGobbler, 30}, {fish::kDen, 40}, {fish::kHeela, 20}, {fish::kPupfish, 10}}},
    };
    for (const auto &[time, shares] : kShares) {
        for (int drawn : {fish::kNegie, fish::kDen, fish::kHeela}) {
            std::map<int, int> loaded;
            for (int i = 0; i < kTries; i++) {
                const int kind = expanded::PoolFish(expanded::kMuskaLackaOasis, drawn, time);
                loaded[expanded::AddedFishKind(expanded::kMuskaLackaOasis, kind, time)]++;
            }
            EXPECT_EQ(loaded.size(), shares.size());
            for (const auto &[kind, share] : shares) {
                EXPECT_NEAR(100.0 * loaded[kind] / kTries, share, 1.0) << time << " " << drawn << " " << kind;
            }
        }
    }
}

TEST(FishPools, EveryOtherFishIsTheGames) {
    for (int spot = 0; spot < kSpots + 3; spot++) {
        for (int kind = -1; kind < kFishKinds; kind++) {
            const bool traded = (spot == expanded::kMatatakiWaterfall && kind == expanded::fish::kGummy) ||
                                (spot == expanded::kEastHarbor && kind == expanded::fish::kPiccoly) ||
                                (spot == expanded::kMuskaLackaOasis && kind >= expanded::fish::kNegie && kind <= expanded::fish::kHeela);
            if (!traded) {
                EXPECT_EQ(expanded::PoolFish(spot, kind, ED_TIME_NIGHT), kind) << spot << " " << kind;
            }
        }
    }
    // Norune keeps its Gummy.
    EXPECT_EQ(Pool(0), kRetailPools[0]);
}

TEST(FishPools, APiccolyLikesOnlyTheMellowBanana) {
    ASSERT_EQ(esa_info[kEvy].item_no, ITEM_EVY);
    ASSERT_EQ(esa_info[expanded::kMellowBanana].item_no, ITEM_MELLOW_BANANA);
    const FishInfo piccoly = Loaded(expanded::fish::kPiccoly);
    for (int bait = 0; bait < FISH_FOOD_KIND_COUNT; bait++) {
        EXPECT_EQ(piccoly.food_affinity[bait], bait == expanded::kMellowBanana ? 1.0f : 0.0f) << bait;
    }
    // In the game's fish_info it takes most baits, the Evy best.
    EXPECT_EQ(GetFishInfo(expanded::fish::kPiccoly)->food_affinity[kEvy], 1.0f);
    EXPECT_EQ(GetFishInfo(expanded::fish::kPiccoly)->food_affinity[expanded::kMellowBanana], 0.2f);
}

TEST(FishPools, APiccolyKeepsItsSizesAndPoints) {
    const FishInfo  piccoly = Loaded(expanded::fish::kPiccoly);
    const FishInfo &game = *GetFishInfo(expanded::fish::kPiccoly);
    EXPECT_EQ(piccoly.model_size, game.model_size);
    EXPECT_EQ(piccoly.min_size, game.min_size);
    EXPECT_EQ(piccoly.max_size, game.max_size);
    EXPECT_EQ(piccoly.min_fp, game.min_fp);
    EXPECT_EQ(piccoly.max_fp, game.max_fp);
}

TEST(FishPools, EveryOtherFishKeepsItsBaits) {
    for (int kind = 0; kind < kFishKinds; kind++) {
        if (kind == expanded::fish::kPiccoly) {
            continue;
        }
        const FishInfo  loaded = Loaded(kind);
        const FishInfo &game = *GetFishInfo(kind);
        for (int bait = 0; bait < FISH_FOOD_KIND_COUNT; bait++) {
            EXPECT_EQ(loaded.food_affinity[bait], game.food_affinity[bait]) << kind << " " << bait;
        }
    }
}

TEST(FishPools, APiccolyBitesOnlyTheMellowBanana) {
    std::srand(1);
    for (int bait = 0; bait < FISH_FOOD_KIND_COUNT; bait++) {
        int bites = Bites(expanded::fish::kPiccoly, bait, 1000);
        if (bait == expanded::kMellowBanana) {
            EXPECT_NEAR(bites, 500, 60); // BiteHook's half of its affinity
        } else {
            EXPECT_EQ(bites, 0) << bait;
        }
    }
}
