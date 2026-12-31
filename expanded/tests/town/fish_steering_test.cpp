#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "character.hpp"
#include "editloop.hpp"
#include "expanded/town/baits.hpp"
#include "expanded/town/fish_kinds.hpp"
#include "expanded/town/fish_steering.hpp"
#include "expanded/town/fishing.hpp"
#include "expanded/town/ika_lights.hpp"
#include "expanded/weapons/ruby/fairys_ring.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "expanded/weapons/toan/mardan.hpp"
#include "fish.hpp"
#include "fishing.hpp"
#include "itemdata.hpp"
#include "savedata.hpp"
#include "stockitem.hpp"
#include "test_support.hpp"
#include "userstatus.hpp"

namespace {

using expanded::test::OptionScope;
using expanded::test::TestSave;
using expanded::test::TownClock;

constexpr int   kSlots = 6;
constexpr float kUnturned = 99.0f;

// The game's clock, an hour into the day and the night.
constexpr float kDay = 0.0f, kNight = 6.0f;

// esa_info's indexes.
constexpr int kPoisonousApple = 6;
constexpr int kCarrot = 8;
constexpr int kPotatoCake = 9;

// The fish of the tests' spot, slot by slot (-1 empty), with the game's liking for each bait: Mardan Garayan for the
// Poisonous Apple, Baron Garayan half as much for the Potato Cake, Umadakara for the Carrot, Negie for the Potato Cake
// (and the fruits a little).
constexpr int kKinds[kSlots] = {expanded::fish::kMardanGarayan, expanded::fish::kBaronGarayan, expanded::fish::kUmadakara, expanded::fish::kNegie, -1, expanded::fish::kNegie};

// The hook, out over the water from the fish.
constexpr float kHook[4] = {40.0f, -9.0f, 30.0f, 1.0f};

FishInfo Info(int kind) {
    FishInfo info = {.model_size = 21.0f, .min_size = 8.0f, .max_size = 16.0f, .min_fp = 15, .max_fp = 40, .food_affinity = {}};
    if (kind == expanded::fish::kMardanGarayan) {
        info.food_affinity[kPoisonousApple] = 1.0f;
    } else if (kind == expanded::fish::kBaronGarayan) {
        info.food_affinity[kPotatoCake] = 0.5f;
    } else if (kind == expanded::fish::kUmadakara) {
        info.food_affinity[kCarrot] = 1.0f;
    } else if (kind == expanded::fish::kNegie) {
        info.food_affinity[kPotatoCake] = 1.0f;
        info.food_affinity[3] = info.food_affinity[4] = info.food_affinity[5] = info.food_affinity[7] = 0.2f;
    }
    return info;
}

class FishSteering : public ::testing::Test {
protected:
    void SetUp() override {
        Fish = fish_.get();
        Chara = &player_;
        esa_type = -1;
        std::copy_n(hookp[0], 4, saved_hook_);
        std::copy_n(kHook, 4, hookp[0]);
        player_.SetPosition(100.0f, 0.0f, 0.0f);
        for (int i = 0; i < kSlots; i++) {
            fish_[i].fish_kind = kKinds[i];
            fish_[i].info = Info(kKinds[i]);
            float position[4] = {0.0f, -12.0f, 10.0f * static_cast<float>(i), 1.0f};
            fish_[i].SetPosition(position);
        }
        Unturn();
    }

    void TearDown() override {
        Fish = saved_fish_;
        Chara = saved_chara_;
        esa_type = saved_esa_;
        std::copy_n(saved_hook_, 4, hookp[0]);
    }

    void Own(int sword) { save_.status().chara_weapons[CHARA_TOAN][2].item_no = static_cast<s16>(sword); }

    void OwnHammer() { save_.status().chara_weapons[CHARA_GORO][1].item_no = ITEM_WEAPON_MAGICAL_HAMMER; }

    void Unturn() {
        for (int i = 0; i < kSlots; i++) {
            fish_[i].target_yaw = kUnturned;
        }
    }

    void Step(int frames) {
        for (int i = 0; i < frames; i++) {
            expanded::FishStep();
        }
    }

    // Each slot, whether it has turned toward the player since Unturn; then Unturn.
    std::vector<bool> Turned() {
        std::vector<bool> turned;
        for (int i = 0; i < kSlots; i++) {
            if (fish_[i].target_yaw == kUnturned) {
                turned.push_back(false);
                continue;
            }
            EXPECT_FLOAT_EQ(fish_[i].target_yaw, atan2f(100.0f, -10.0f * static_cast<float>(i))) << i;
            turned.push_back(true);
        }
        Unturn();
        return turned;
    }

    // The frame of steps that turn a slot, over frames steps.
    std::vector<int> TurnsOf(int slot, int frames) {
        std::vector<int> turns;
        for (int frame = 0; frame < frames; frame++) {
            Step(1);
            if (Turned()[slot]) {
                turns.push_back(frame);
            }
        }
        return turns;
    }

    // Each slot's turn since Unturn: 'p' toward the player, 'h' away from the hook, '?' elsewhere, '.' none; then
    // Unturn.
    std::string Turns() {
        std::string turns;
        for (int i = 0; i < kSlots; i++) {
            const float yaw = fish_[i].target_yaw, z = 10.0f * static_cast<float>(i);
            if (yaw == kUnturned) {
                turns += '.';
            } else if (std::abs(yaw - atan2f(100.0f, -z)) < 1e-5f) {
                turns += 'p';
            } else if (std::abs(yaw - atan2f(-kHook[0], z - kHook[2])) < 1e-5f) {
                turns += 'h';
            } else {
                turns += '?';
            }
        }
        Unturn();
        return turns;
    }

    // The turns of each of frames steps that turns a fish, by the step.
    std::map<int, std::string> TurnFrames(int frames) {
        std::map<int, std::string> turns;
        for (int frame = 0; frame < frames; frame++) {
            Step(1);
            if (std::string turned = Turns(); turned != "......") {
                turns[frame] = turned;
            }
        }
        return turns;
    }

    TestSave                 save_;
    std::unique_ptr<CFish[]> fish_ = std::make_unique<CFish[]>(kSlots);
    CCharacter               player_;
    CFish                   *saved_fish_ = Fish;
    CCharacter              *saved_chara_ = Chara;
    int                      saved_esa_ = esa_type;
    float                    saved_hook_[4] = {};
};

const std::vector<bool> kNone(kSlots, false);
const std::vector<bool> kEveryFish = {true, true, true, true, false, true};

std::vector<bool> Only(int slot) {
    std::vector<bool> turned(kSlots, false);
    turned[slot] = true;
    return turned;
}

} // namespace

TEST_F(FishSteering, TheWaterfallAndEastHarborTurnEveryFishEvery600Frames) {
    for (int spot : {expanded::kMatatakiWaterfall, expanded::kEastHarbor}) {
        expanded::FishSpotLoaded(spot);
        Step(1);
        EXPECT_EQ(Turned(), kEveryFish) << spot;
        Step(expanded::kSteerFrames - 1);
        EXPECT_EQ(Turned(), kNone) << spot;
        Step(1);
        EXPECT_EQ(Turned(), kEveryFish) << spot;
        Step(expanded::kSteerFrames - 1);
        EXPECT_EQ(Turned(), kNone) << spot;
    }
}

TEST_F(FishSteering, OtherSpotsLeaveTheFishAlone) {
    esa_type = kPotatoCake;
    for (int spot : {0, 1, 4, 5}) {
        expanded::FishSpotLoaded(spot);
        Step(2 * expanded::kSteerFrames);
        EXPECT_EQ(Turned(), kNone) << spot;
    }
}

TEST_F(FishSteering, AFishAtThePlayerKeepsItsCourse) {
    expanded::FishSpotLoaded(expanded::kMatatakiWaterfall);
    float at_player[4] = {100.0f, -12.0f, 0.0f, 1.0f};
    fish_[0].SetPosition(at_player);
    Step(1);
    EXPECT_EQ(fish_[0].target_yaw, kUnturned);
}

TEST_F(FishSteering, AMardanSwordTurnsItsFishByTheirLikingForTheBait) {
    esa_type = kPoisonousApple;
    for (int i = 0; i < 3; i++) {
        const int sword = ITEM_WEAPON_MARDAN_EINS + i;
        const int every = expanded::kMardanSteerFrames[i];
        Own(sword);
        expanded::FishSpotLoaded(0);
        // The Mardan Garayan likes the apple: turned on the first frame, then every 240, 180 or 120 frames.
        EXPECT_EQ(TurnsOf(0, 2 * every + 1), (std::vector<int>{0, every, 2 * every})) << sword;
    }

    // The Baron Garayan likes the Potato Cake half as much: half as often. The Negie likes it as well, but is not a
    // Mardan sword's fish.
    Own(ITEM_WEAPON_MARDAN_EINS);
    esa_type = kPotatoCake;
    expanded::FishSpotLoaded(0);
    Step(1);
    EXPECT_EQ(Turned(), Only(1));
    Step(479);
    EXPECT_EQ(Turned(), kNone);
    Step(1);
    EXPECT_EQ(Turned(), Only(1));

    // The Umadakara likes the Carrot.
    esa_type = kCarrot;
    expanded::FishSpotLoaded(0);
    EXPECT_EQ(TurnsOf(2, 481), (std::vector<int>{0, 240, 480}));
}

// A Tsukikage owned, at night (Moonlit Bait) the Baron Garayan likes the Potato Cake as much as the Mardan Garayan the
// apple: turned every 240 frames rather than 480.
TEST_F(FishSteering, MoonlitBaitTurnsTheBaronGarayanTwiceAsOften) {
    Own(ITEM_WEAPON_MARDAN_EINS);
    save_.stock().weapons[0].item_no = ITEM_WEAPON_TSUKIKAGE;
    esa_type = kPotatoCake;
    {
        TownClock night(kNight);
        expanded::FishSpotLoaded(0);
        EXPECT_EQ(TurnsOf(1, 481), (std::vector<int>{0, 240, 480}));
    }
    {
        TownClock day(kDay);
        expanded::FishSpotLoaded(0);
        EXPECT_EQ(TurnsOf(1, 481), (std::vector<int>{0, 480}));
    }
}

TEST_F(FishSteering, TheBaitLastOnTheHookCountsAfterASwitch) {
    Own(ITEM_WEAPON_MARDAN_EINS);
    expanded::FishSpotLoaded(0);
    esa_type = kCarrot;
    Step(1);
    EXPECT_EQ(Turned(), Only(2));

    // Switched to the apple: the Mardan Garayan turns at once, the Umadakara no more.
    esa_type = kPoisonousApple;
    Step(1);
    EXPECT_EQ(Turned(), Only(0));
    Step(200);
    EXPECT_EQ(Turned(), kNone);

    // Eaten off the hook: the apple still counts.
    esa_type = -1;
    Step(39);
    EXPECT_EQ(Turned(), kNone);
    Step(1);
    EXPECT_EQ(Turned(), Only(0));
    Step(239);
    EXPECT_EQ(Turned(), kNone);
    Step(1);
    EXPECT_EQ(Turned(), Only(0));
}

// Expanded's baits, liked by kind (town/baits.hpp): the Baron Garayan likes the Fruit of Eden fully, no fish Cheese.
TEST_F(FishSteering, AMardanSwordTurnsTheBaronGarayanToTheFruitOfEdenAndNoFishToCheese) {
    Own(ITEM_WEAPON_MARDAN_EINS);
    esa_type = expanded::ExtraBaitType(ITEM_FRUIT_OF_EDEN);
    expanded::FishSpotLoaded(0);
    Step(1);
    EXPECT_EQ(Turned(), Only(1));
    Step(239);
    EXPECT_EQ(Turned(), kNone);
    Step(1);
    EXPECT_EQ(Turned(), Only(1));

    esa_type = expanded::ExtraBaitType(ITEM_CHEESE);
    expanded::FishSpotLoaded(0);
    Step(1000);
    EXPECT_EQ(Turned(), kNone);
}

TEST_F(FishSteering, NoBaitYetOrNoSwordTurnsNothing) {
    Own(ITEM_WEAPON_ARISE_MARDAN);
    expanded::FishSpotLoaded(0);
    Step(1000);
    EXPECT_EQ(Turned(), kNone);

    Own(0);
    esa_type = kPoisonousApple;
    expanded::FishSpotLoaded(0);
    Step(1000);
    EXPECT_EQ(Turned(), kNone);
}

TEST_F(FishSteering, TheSwordOwnedAsTheFishLoadCounts) {
    esa_type = kPoisonousApple;
    expanded::FishSpotLoaded(0);
    Own(ITEM_WEAPON_ARISE_MARDAN);
    Step(500);
    EXPECT_EQ(Turned(), kNone);
    expanded::FishSpotLoaded(0);
    Step(1);
    EXPECT_EQ(Turned(), Only(0));
}

TEST_F(FishSteering, WithoutWeaponAbilitiesOnlyTheSpotsTurnFish) {
    OptionScope options;
    ASSERT_TRUE(options.Set(expanded::kWeaponAbilities, false));
    Own(ITEM_WEAPON_ARISE_MARDAN);
    esa_type = kPoisonousApple;
    expanded::FishSpotLoaded(expanded::kEastHarbor);
    Step(1);
    EXPECT_EQ(Turned(), kEveryFish);
    Step(expanded::kSteerFrames - 1);
    EXPECT_EQ(Turned(), kNone);
}

TEST_F(FishSteering, TheMagicalHammerTurnsFishWithNoLikingForTheBaitAwayFromTheHook) {
    OwnHammer();
    esa_type = kCarrot;
    expanded::FishSpotLoaded(0);
    // Only the Umadakara likes the Carrot: the others turn away from the hook every 300 frames, the slots 50 apart.
    EXPECT_EQ(TurnFrames(601), (std::map<int, std::string>{
                                   {0,   "h....."},
                                   {50,  ".h...."},
                                   {150, "...h.."},
                                   {250, ".....h"},
                                   {300, "h....."},
                                   {350, ".h...."},
                                   {450, "...h.."},
                                   {550, ".....h"},
                                   {600, "h....."}
    }));
}

TEST_F(FishSteering, AFishWithAnyLikingForTheBaitIsLeftAlone) {
    OwnHammer();
    // The Baron Garayan and the Negies like the Potato Cake.
    esa_type = kPotatoCake;
    expanded::FishSpotLoaded(0);
    EXPECT_EQ(TurnFrames(300), (std::map<int, std::string>{
                                   {0,   "h....."},
                                   {100, "..h..."}
    }));

    // The Negies like the Throbbing Cherry a little.
    esa_type = 3;
    expanded::FishSpotLoaded(0);
    EXPECT_EQ(TurnFrames(300), (std::map<int, std::string>{
                                   {0,   "h....."},
                                   {50,  ".h...."},
                                   {100, "..h..."}
    }));
}

TEST_F(FishSteering, BaitWardGoesByExpandedsBaitsLikings) {
    OwnHammer();
    // Only the Baron Garayan likes the Fruit of Eden.
    esa_type = expanded::kFirstExtraBait;
    expanded::FishSpotLoaded(0);
    EXPECT_EQ(TurnFrames(300), (std::map<int, std::string>{
                                   {0,   "h....."},
                                   {100, "..h..."},
                                   {150, "...h.."},
                                   {250, ".....h"}
    }));

    // No fish likes Cheese.
    esa_type = expanded::kFirstExtraBait + 1;
    expanded::FishSpotLoaded(0);
    EXPECT_EQ(TurnFrames(300), (std::map<int, std::string>{
                                   {0,   "h....."},
                                   {50,  ".h...."},
                                   {100, "..h..."},
                                   {150, "...h.."},
                                   {250, ".....h"}
    }));
}

TEST_F(FishSteering, BaitWardGoesByTheBaitLastOnTheHook) {
    OwnHammer();
    expanded::FishSpotLoaded(0);
    esa_type = kCarrot;
    Step(100);
    Unturn();
    // Switched to the apple and eaten off the hook: the Umadakara has no liking for the apple.
    esa_type = kPoisonousApple;
    Step(1);
    esa_type = -1;
    EXPECT_EQ(Turns(), "..h...");
}

TEST_F(FishSteering, NoBaitYetWardsNoFish) {
    OwnHammer();
    expanded::FishSpotLoaded(0);
    EXPECT_TRUE(TurnFrames(600).empty());

    // The waterfall turns every fish toward the player.
    expanded::FishSpotLoaded(expanded::kMatatakiWaterfall);
    EXPECT_EQ(TurnFrames(600), (std::map<int, std::string>{
                                   {0, "pppp.p"}
    }));
}

TEST_F(FishSteering, WithoutAMagicalHammerNoFishIsWarded) {
    esa_type = kCarrot;
    expanded::FishSpotLoaded(0);
    EXPECT_TRUE(TurnFrames(600).empty());

    // Owned as the fish load: one in the storage counts.
    save_.stock().weapons[0].item_no = ITEM_WEAPON_MAGICAL_HAMMER;
    EXPECT_TRUE(TurnFrames(600).empty());
    expanded::FishSpotLoaded(0);
    EXPECT_EQ(TurnFrames(1), (std::map<int, std::string>{
                                 {0, "h....."}
    }));
}

TEST_F(FishSteering, WithoutWeaponAbilitiesNoFishIsWarded) {
    OptionScope options;
    ASSERT_TRUE(options.Set(expanded::kWeaponAbilities, false));
    OwnHammer();
    esa_type = kCarrot;
    expanded::FishSpotLoaded(0);
    EXPECT_TRUE(TurnFrames(600).empty());
    expanded::FishSpotLoaded(expanded::kEastHarbor);
    EXPECT_EQ(TurnFrames(600), (std::map<int, std::string>{
                                   {0, "pppp.p"}
    }));
}

TEST_F(FishSteering, AtTheWaterfallAndEastHarborAWardedFishIsNotTurnedTowardThePlayer) {
    OwnHammer();
    esa_type = kCarrot;
    for (int spot : {expanded::kMatatakiWaterfall, expanded::kEastHarbor}) {
        expanded::FishSpotLoaded(spot);
        // The Umadakara likes the Carrot and turns toward the player; the others turn away from the hook alone.
        EXPECT_EQ(TurnFrames(601), (std::map<int, std::string>{
                                       {0,   "h.p..."},
                                       {50,  ".h...."},
                                       {150, "...h.."},
                                       {250, ".....h"},
                                       {300, "h....."},
                                       {350, ".h...."},
                                       {450, "...h.."},
                                       {550, ".....h"},
                                       {600, "h.p..."}
        }))
            << spot;
    }
}

TEST_F(FishSteering, TheMardanSwordsAndTheMagicalHammerNeverTurnTheSameFish) {
    Own(ITEM_WEAPON_MARDAN_EINS);
    OwnHammer();
    esa_type = kPoisonousApple;
    expanded::FishSpotLoaded(0);
    // The Mardan Garayan likes the apple: toward the player every 240 frames. The others have no liking for it.
    EXPECT_EQ(TurnFrames(481), (std::map<int, std::string>{
                                   {0,   "p....."},
                                   {50,  ".h...."},
                                   {100, "..h..."},
                                   {150, "...h.."},
                                   {240, "p....."},
                                   {250, ".....h"},
                                   {350, ".h...."},
                                   {400, "..h..."},
                                   {450, "...h.."},
                                   {480, "p....."}
    }));
}

TEST_F(FishSteering, AFishAtTheHookKeepsItsCourse) {
    float at_hook[4] = {kHook[0], -12.0f, kHook[2], 1.0f};
    fish_[0].SetPosition(at_hook);
    expanded::TurnFishAway(fish_[0], kHook);
    EXPECT_EQ(fish_[0].target_yaw, kUnturned);
}

TEST(MardanSteerFrames, TheSwordsPaceOverTheFishsLiking) {
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_MARDAN_EINS, expanded::fish::kMardanGarayan, 1.0f), 240);
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_MARDAN_TWEI, expanded::fish::kBaronGarayan, 0.5f), 360);
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_ARISE_MARDAN, expanded::fish::kUmadakara, 1.0f), 120);
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_ARISE_MARDAN, expanded::fish::kUmadakara, 0.2f), 600);
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_ARISE_MARDAN, expanded::fish::kNegie, 1.0f), 0);
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_MARDAN_EINS, expanded::fish::kMardanGarayan, 0.0f), 0);
    EXPECT_EQ(expanded::MardanSteerFrames(0, expanded::fish::kMardanGarayan, 1.0f), 0);
    EXPECT_EQ(expanded::MardanSteerFrames(ITEM_WEAPON_BASELARD, expanded::fish::kMardanGarayan, 1.0f), 0);
}

TEST_F(FishSteering, FishHeldUpGlowAtBrownbooAndYellowDropsAndTheShapesInTheWaterAtYellowDropsAlone) {
    const auto light = [](const CCharacter &character) {
        float ambient[4] = {10.0f, 20.0f, 30.0f, 128.0f};
        expanded::FishSpotLight(character, ambient);
        return std::vector<float>(ambient, ambient + 4);
    };
    const std::vector<float> plain = {10.0f, 20.0f, 30.0f, 128.0f}, glowing = {50.0f, 60.0f, 70.0f, 128.0f},
                             fainter = {50.0f, 60.0f, 70.0f, 128.0f};
    for (int spot = 0; spot <= expanded::kYellowDropsSpot; spot++) {
        expanded::FishSpotLoaded(spot);
        const auto &shape = spot == expanded::kYellowDropsSpot ? glowing : plain;
        const auto &held = spot == expanded::kBrownbooSpot ? fainter : shape;
        for (int i = 0; i < kSlots; i++) {
            EXPECT_EQ(light(fish_[i].model), shape) << spot << " " << i;
            EXPECT_EQ(light(fish_[i].angle_model), held) << spot << " " << i;
        }
        EXPECT_EQ(light(player_), plain) << spot;
    }
    // An Ika with its lights on takes that share of it: 20.
    fish_[0].angle_model.fade[0] = expanded::kIkaLitSkin;
    EXPECT_NEAR(light(fish_[0].angle_model)[0], 30.0f, 1e-4f);
    Fish = nullptr; // the spot left
    EXPECT_EQ(light(fish_[0].model), plain);
}
