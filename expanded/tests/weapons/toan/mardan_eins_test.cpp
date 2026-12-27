#include <gtest/gtest.h>

#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "btactstatus.hpp"
#include "character.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/dungeon/floor_characters.hpp"
#include "expanded/dungeon/floor_height.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/town/fish_kinds.hpp"
#include "expanded/weapons/toan/mardan_eins.hpp"
#include "expanded/weapons/toan/mardan_eins/ripples.hpp"
#include "fish.hpp"
#include "framevu1.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "savedata.hpp"
#include "shot_effect.hpp"
#include "test_support.hpp"
#include "userstatus.hpp"
#include "weaponelement.hpp"

namespace {

using expanded::FishSummonPhase;
using expanded::test::TestFloor;
using expanded::test::TestSave;
using expanded::test::Wielding;
namespace fish = expanded::fish;
namespace ripples = expanded::mardan_eins;

// ---- The multiplier, the best catch and the spot ----

TEST(FishSummonMultiplier, IsTheFishsPointsOverFourteen) {
    // A Nonky at its largest (19) is worth 25 points; a Kaiji of 14, 35.
    EXPECT_FLOAT_EQ(expanded::FishSummonMultiplier(fish::kNonky, 19.0f), 25.0f / 14.0f);
    EXPECT_FLOAT_EQ(expanded::FishSummonMultiplier(fish::kKaiji, 14.0f), 2.5f);
}

TEST(FishSummonMultiplier, IsHalvedForAnUmadakaraAndTheGarayans) {
    EXPECT_FLOAT_EQ(expanded::FishSummonMultiplier(fish::kUmadakara, 16.0f), 200.0f / 28.0f);
    EXPECT_FLOAT_EQ(expanded::FishSummonMultiplier(fish::kMardanGarayan, 16.0f), 400.0f / 28.0f);
    EXPECT_FLOAT_EQ(expanded::FishSummonMultiplier(fish::kBaronGarayan, 30.0f), 1000.0f / 28.0f);
}

TEST(FishSummonMultiplier, IsNothingForNoFish) {
    EXPECT_EQ(expanded::FishSummonMultiplier(-1, 10.0f), 0.0f);
    EXPECT_EQ(expanded::FishSummonMultiplier(fish::kBobo, 0.0f), 0.0f);
}

TEST(FishSwimPace, SetsTheFastAndTheSlowApart) {
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kKaiji), 2.0f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kHamahama), 1.5f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kHeela), 1.5f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kUmadakara), 1.5f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kBon), 0.5f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kPiccoly), 0.5f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kTarton), 0.5f);
    EXPECT_FLOAT_EQ(expanded::FishSwimPace(fish::kNonky), 1.0f);
}

TEST(BestCatchSize, IsTheKindsLargestRecordInTenths) {
    std::vector<SV_FISH_DATA> records = {
        {fish::kNonky, 152.0f, 0, 0},
        {fish::kBobo,  190.0f, 0, 0},
        {fish::kNonky, 187.0f, 0, 0},
        {-1,           0.0f,   0, 0},
    };
    EXPECT_FLOAT_EQ(expanded::BestCatchSize(records, fish::kNonky), 18.7f);
    EXPECT_FLOAT_EQ(expanded::BestCatchSize(records, fish::kBobo), 19.0f);
    EXPECT_EQ(expanded::BestCatchSize(records, fish::kDen), 0.0f);
}

TEST(SummonSpot, IsAheadOfToanWithNoTarget) {
    const float player[3] = {10.0f, 2.0f, 20.0f};
    float       spot[3];
    expanded::SummonSpot(player, 0.0f, nullptr, spot);
    EXPECT_FLOAT_EQ(spot[0], 10.0f);
    EXPECT_FLOAT_EQ(spot[2], 20.0f + expanded::kSummonAhead);
}

TEST(SummonSpot, IsMidwayToANearTarget) {
    const float player[3] = {0.0f, 0.0f, 0.0f};
    const float target[3] = {30.0f, 0.0f, 0.0f};
    float       spot[3];
    expanded::SummonSpot(player, 0.0f, target, spot);
    EXPECT_FLOAT_EQ(spot[0], 15.0f);
    EXPECT_FLOAT_EQ(spot[2], 0.0f);
}

TEST(SummonSpot, IsAheadWhenTheTargetsMidpointIsFarther) {
    const float player[3] = {0.0f, 0.0f, 0.0f};
    const float target[3] = {100.0f, 0.0f, 0.0f};
    float       spot[3];
    expanded::SummonSpot(player, 0.0f, target, spot);
    EXPECT_FLOAT_EQ(spot[0], 0.0f);
    EXPECT_FLOAT_EQ(spot[2], expanded::kSummonAhead);
}

TEST(FishBodyMiddle, StandsAboveTheMouthSquareToItsWay) {
    const float at[3] = {1.0f, 6.0f, 2.0f};
    const float level[3] = {0.0f, 0.0f, 1.0f}, climbing[3] = {0.0f, 0.6f, 0.8f};
    float       small[3], large[3], tilted[3];
    expanded::FishBodyMiddle(fish::kNonky, 10.0f, at, level, small);
    expanded::FishBodyMiddle(fish::kNonky, 20.0f, at, level, large);
    expanded::FishBodyMiddle(fish::kNonky, 20.0f, at, climbing, tilted);
    EXPECT_GT(small[1], at[1]);
    EXPECT_NEAR(large[1] - at[1], 2.0f * (small[1] - at[1]), 1e-4f); // it grows with the fish
    EXPECT_FLOAT_EQ(large[2], at[2]);
    const float up[3] = {tilted[0] - at[0], tilted[1] - at[1], tilted[2] - at[2]};
    EXPECT_NEAR(up[1] * climbing[1] + up[2] * climbing[2], 0.0f, 1e-4f);
    EXPECT_NEAR(std::hypot(up[1], up[2]), large[1] - at[1], 1e-4f);
}

TEST(FishHover, KeepsASmallFishAtSixAndABigOneClearOfTheFloor) {
    EXPECT_FLOAT_EQ(expanded::FishHover(fish::kGummy, 12.0f), expanded::kFishHover);
    // A Baron Garayan of 45 hangs 8.1 x 45 / 21 below its mouth.
    EXPECT_NEAR(expanded::FishHover(fish::kBaronGarayan, 45.0f), 8.1f * 45.0f / 21.0f + expanded::kFishClearance, 0.01f);
}

// Where a rotation about x, then y, then z takes v.
std::array<float, 3> Turned(const float *r, std::array<float, 3> v) {
    const float sx = std::sin(r[0]), cx = std::cos(r[0]), sy = std::sin(r[1]), cy = std::cos(r[1]), sz = std::sin(r[2]), cz = std::cos(r[2]);
    v = {v[0], v[1] * cx - v[2] * sx, v[1] * sx + v[2] * cx};
    v = {v[0] * cy + v[2] * sy, v[1], -v[0] * sy + v[2] * cy};
    return {v[0] * cz - v[1] * sz, v[0] * sz + v[1] * cz, v[2]};
}

TEST(FishRotation, KeepsTheHeadingHoweverItIsRolled) {
    constexpr float kQuarter = 1.5707963f;
    for (const std::array<float, 3> &heading : {
             std::array{0.0f,   0.0f, 1.0f },
             std::array{0.6f,   0.0f, -0.8f},
             std::array{-0.48f, 0.6f, 0.64f}
    }) {
        for (float roll : {0.0f, kQuarter}) {
            float rotation[3];
            expanded::FishRotation(heading.data(), roll, rotation);
            const auto nose = Turned(rotation, {0.0f, 0.0f, 1.0f}), back = Turned(rotation, {0.0f, 1.0f, 0.0f});
            for (int i = 0; i < 3; i++) {
                EXPECT_NEAR(nose[i], heading[i], 1e-5f) << roll;
            }
            // Its back is up as far as the heading lets it, or level once it lies on its side.
            EXPECT_NEAR(back[1], roll == 0.0f ? std::hypot(heading[0], heading[2]) : 0.0f, 1e-5f);
        }
    }
}

TEST(FishGlow, EachKindHasABrightColour) {
    for (int kind = 0; kind < fish::kKindCount; kind++) {
        if (kind == 8) {
            continue;
        }
        auto glow = expanded::FishGlow(kind);
        EXPECT_EQ(std::max({glow[0], glow[1], glow[2]}), 255) << kind;
    }
}

// ---- The summon ----

bool r1_held = false;

bool HeldR1() {
    return r1_held;
}

int FirstKind(int) {
    return 0;
}

// The fish's character, stood in for: a root and a child.
CFrameVu1                fish_frames[2];
std::vector<std::string> loaded;

bool FakeFish(CCharacter &chara, CDataAlloc2<1> &, const char *path, const char *) {
    chara.Initialize();
    loaded.emplace_back(path);
    for (CFrameVu1 &frame : fish_frames) {
        frame.Initialize();
    }
    std::strncpy(fish_frames[0].name, "null1", sizeof(fish_frames[0].name) - 1);
    fish_frames[1].SetParent(&fish_frames[0]);
    chara.frame = &fish_frames[0];
    return true;
}

// The ripples, stood in for: one slot with its clip 1-82, a root with a bubble group (its cluster under it) and a
// ripple under it.
CFrameVu1   ripple_frames[4], bare_ripples[ripples::kRipplesShots];
MOTION_INFO ripple_keys[1] = {
    {1, 82, 0.26f, 0}
};

bool FakeRipples(CSHOT_EFFECT &effect, CDataAlloc2<1> &, BT_SHOT_EFFECT *description, int shots, const char *) {
    effect.Initialize();
    effect.effect_data = description;
    effect.slot_count = shots;
    for (CFrameVu1 &frame : ripple_frames) {
        frame.Initialize();
    }
    std::strncpy(ripple_frames[0].name, "null7", sizeof(ripple_frames[0].name) - 1);
    std::strncpy(ripple_frames[1].name, "awa_3", sizeof(ripple_frames[1].name) - 1);
    std::strncpy(ripple_frames[2].name, "grid1__cappz14", sizeof(ripple_frames[2].name) - 1);
    std::strncpy(ripple_frames[3].name, "null2_1_3", sizeof(ripple_frames[3].name) - 1);
    ripple_frames[1].SetParent(&ripple_frames[0]);
    ripple_frames[3].SetParent(&ripple_frames[1]);
    ripple_frames[2].SetParent(&ripple_frames[0]);
    for (int shot = 0; shot < shots; shot++) { // the shots past the first with a bare root
        CFrameVu1 &root = shot == 0 ? ripple_frames[0] : bare_ripples[shot];
        if (shot > 0) {
            root.Initialize();
        }
        effect.chara[shot].Initialize();
        effect.chara[shot].frame = &root;
        effect.chara[shot].motion_type.motion_info = ripple_keys;
    }
    return true;
}

// Toan out with the Mardan Eins (attack 100, Fire selected), standing at the origin facing +z on a floor of no polygons,
// a Nonky of 19 in the records; the fish's character and the ripples stood in for.
class FishSummon : public ::testing::Test {
protected:
    explicit FishSummon(int chara = CHARA_TOAN, int weapon = ITEM_WEAPON_MARDAN_EINS, int sphere = 0)
        : wielding_(weapon, sphere), chara_(chara) {}

    void SetUp() override {
        BtActStatus = {};
        floor_.status().cur_chara = chara_;
        wielding_.weapon().attack = 100;
        wielding_.weapon().best_elem = WEAPON_ELEMENT_FIRE;
        saved_event_ = BtEventMode;
        BtEventMode = 0;
        saved_map_ = NowDngMap;
        NowDngMap = nullptr;
        for (int i = 0; i < 3; i++) {
            saved_pos_[i] = CharaMain.pos[i];
            CharaMain.pos[i] = 0.0f;
        }
        CharaMain.GetRotation(saved_rot_);
        CharaMain.SetRotation(0.0f, 0.0f, 0.0f);
        saved_data_ = NowColData;
        NowColData = data_.get();
        SaveData->SetFishingRank(fish::kNonky, 190.0f);
        loaded.clear();
        expanded::FloorCharactersClear();
        expanded::SetFloorCharacterLoader(FakeFish);
        expanded::SetShotEffectLoader(FakeRipples);
        expanded::ShotEffectsClear();
        expanded::EnterShotEffect(ripples::RipplesEffect(), ripples::kRipplesShots, ripples::kRipplesFile);
        expanded::SetFishSummonGuardButton(HeldR1);
        expanded::SetFishSummonKindRoll(FirstKind);
        expanded::FishSummonReset();
        r1_held = false;
    }

    void TearDown() override {
        expanded::FishSummonReset();
        expanded::SetFishSummonGuardButton(nullptr);
        expanded::SetFishSummonKindRoll(nullptr);
        expanded::ShotEffectsClear();
        expanded::SetShotEffectLoader(nullptr);
        expanded::SetFloorCharacterLoader(nullptr);
        expanded::FloorCharactersClear();
        NowColData = saved_data_;
        for (int i = 0; i < 3; i++) {
            CharaMain.pos[i] = saved_pos_[i];
        }
        CharaMain.SetRotation(saved_rot_[0], saved_rot_[1], saved_rot_[2]);
        NowDngMap = saved_map_;
        BtEventMode = saved_event_;
        BtActStatus = {};
        r1_held = false;
    }

    void Guard(bool on) {
        r1_held = on;
        BtActStatus.guard_mode = on ? 5 : 0;
    }

    void Steps(int frames) {
        for (int frame = 0; frame < frames; frame++) {
            expanded::FishSummonStep();
        }
    }

    // Held long enough to call one, then let go.
    void Call() {
        Guard(true);
        Steps(expanded::kSummonGuardFrames + 1);
        Guard(false);
    }

    // Called and risen to its hover.
    void CallAndRise() {
        Call();
        Steps(expanded::kFishRiseStart + expanded::kFishRiseFrames);
    }

    // monster standing at (x, 0, z), in play, with a body sphere of radius 3 at height 6.
    void Stand(int monster, float x, float z) {
        MONSTOR &live = floor_.unit().monster[monster];
        live.state = 2;
        live.revealed = -1;
        live.hp = 100;
        live.max_hp = 100;
        live.collision_radius = 4.0f;
        CCharacter &body = floor_.unit().chara[monster][0];
        body.pos[0] = x;
        body.pos[2] = z;
        MONSTOR_EFFECT_STATE &effect = floor_.unit().effect[monster];
        effect.position[0][0] = x;
        effect.position[0][1] = 6.0f;
        effect.position[0][2] = z;
        effect.position[0][3] = 1.0f;
        effect.radius[0] = 3.0f;
        effect.timer[0] = 1;
    }

    std::vector<COLLISION_HIT *> Planted() {
        std::vector<COLLISION_HIT *> hits;
        for (int i = 0; i < 96; i++) {
            if (NowColData->active[i] != 0) {
                hits.push_back(&NowColData->hit[i]);
            }
        }
        return hits;
    }

    float FishHeight() {
        float at[3];
        expanded::SummonedFishAt(at);
        return at[1];
    }

    TestSave                        save_;
    TestFloor                       floor_;
    Wielding                        wielding_;
    int                             chara_;
    std::unique_ptr<CCollisionData> data_ = std::make_unique<CCollisionData>();
    CCollisionData                 *saved_data_ = nullptr;
    CDungeonMap                    *saved_map_ = nullptr;
    float                           saved_pos_[3] = {};
    float                           saved_rot_[4] = {};
    s32                             saved_event_ = 0;
};

TEST_F(FishSummon, ASecondOfGuardCallsUpTheBestCatch) {
    Guard(true);
    Steps(expanded::kSummonGuardFrames);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kIdle);
    Steps(1);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kRising);
    EXPECT_EQ(expanded::SummonedFishKind(), fish::kNonky);
    EXPECT_FLOAT_EQ(expanded::SummonedFishSize(), 19.0f);
    ASSERT_EQ(loaded.size(), 1u);
    EXPECT_EQ(loaded[0], "expanded/fish/f03a.chr"); // its own pack, not the angling's
    EXPECT_TRUE(ripples::RipplesPlaying());
}

TEST_F(FishSummon, NoCatchNoFish) {
    for (SV_FISH_DATA &record : SaveData->GetFishingRanks()) {
        record = {-1, 0.0f, 0.0f, 0.0f};
    }
    Call();
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kIdle);
}

TEST_F(FishSummon, OnlyTheMardanSwordsCallOne) {
    wielding_.weapon().item_no = ITEM_WEAPON_BASELARD;
    Call();
    EXPECT_EQ(expanded::FishSummonCount(), 0);
}

TEST_F(FishSummon, EachMardanSwordHasItsOwnNumberUpAtOnce) {
    const std::pair<int, int> swords[] = {
        {ITEM_WEAPON_MARDAN_EINS,  1},
        {ITEM_WEAPON_MARDAN_TWEI,  2},
        {ITEM_WEAPON_ARISE_MARDAN, 3},
    };
    for (auto [sword, most] : swords) {
        wielding_.weapon().item_no = static_cast<s16>(sword);
        Steps(1);
        EXPECT_EQ(expanded::FishSummonCount(), 0) << sword; // the last sword's went with it
        for (int call = 1; call <= 4; call++) {
            Call();
            Steps(1);
            EXPECT_EQ(expanded::FishSummonCount(), std::min(call, most)) << sword;
        }
    }
}

TEST_F(FishSummon, HoldingTheGuardOnCallsNoSecond) {
    wielding_.weapon().item_no = ITEM_WEAPON_ARISE_MARDAN;
    Guard(true);
    Steps(3 * expanded::kSummonGuardFrames);
    EXPECT_EQ(expanded::FishSummonCount(), 1);
}

TEST_F(FishSummon, TwoOfAKindHaveAModelEach) {
    wielding_.weapon().item_no = ITEM_WEAPON_ARISE_MARDAN;
    for (int call = 0; call < 3; call++) {
        Call();
        Steps(1);
    }
    EXPECT_EQ(loaded.size(), 3u); // the same pack, once a fish
    // A place freed and filled again takes up the model it left.
    Steps(expanded::kFishLifeFrames);
    Call();
    EXPECT_EQ(loaded.size(), 3u);
}

TEST_F(FishSummon, EachFishHasItsOwnTwentySeconds) {
    wielding_.weapon().item_no = ITEM_WEAPON_MARDAN_TWEI;
    CallAndRise();
    Steps(300);
    const int first = expanded::kFishRiseStart + expanded::kFishRiseFrames + 300; // the first's age
    Call();
    ASSERT_EQ(expanded::FishSummonCount(), 2);
    const int call = expanded::kSummonGuardFrames + 1;
    Steps(expanded::kFishLifeFrames - first - call);
    EXPECT_EQ(expanded::FishSummonState(0), FishSummonPhase::kGoing);
    EXPECT_EQ(expanded::FishSummonState(1), FishSummonPhase::kSwimming);
    Steps(expanded::kDiscShrinkFrames);
    EXPECT_EQ(expanded::FishSummonCount(), 1);
    EXPECT_EQ(expanded::FishSummonState(1), FishSummonPhase::kSwimming);
    Steps(first + call);
    EXPECT_EQ(expanded::FishSummonCount(), 0);
}

TEST_F(FishSummon, TheBubblesRiseFromTheRipplesMiddle) {
    Call();
    // The cluster's bubbles are (21.1, -12.9) from its frame: moved in, they are close about the middle.
    EXPECT_FLOAT_EQ(ripple_frames[1].local[3][1], ripples::kBubbleLift);
    EXPECT_LT(std::hypot(ripple_frames[3].local[3][0] + 21.1f, ripple_frames[3].local[3][2] - 12.9f), 20.0f);
    EXPECT_FLOAT_EQ(ripple_frames[2].local[3][1], 0.0f); // the ripples stay on the ground
}

// Floor 2 higher to one side of the spot, and a ledge 10 up on the other.
bool UnevenFloor(float x, float, float from, float *ground) {
    *ground = x > 5.0f ? 2.0f : 0.0f;
    if (x < -5.0f && from >= 10.0f) {
        *ground = 10.0f;
    }
    return true;
}

TEST_F(FishSummon, TheRipplesLieOverTheHighestFloorUnderThem) {
    expanded::SetFloorSearch(UnevenFloor);
    const float   spot[3] = {0.0f, 0.0f, 0.0f};
    CSHOT_EFFECT *effect = expanded::ShotEffectAt(expanded::ShotEffectIndex(ripples::RipplesEffect()));
    EXPECT_TRUE(ripples::RipplesStart(spot));
    EXPECT_FLOAT_EQ(effect->chara[0].pos[1], 2.0f + ripples::kRipplesLift); // over the rise, not up on the ledge
    expanded::SetFloorSearch(nullptr);
}

TEST_F(FishSummon, ItRisesOutOfTheGroundToItsHover) {
    Call();
    EXPECT_LT(FishHeight(), 0.0f);
    Steps(expanded::kFishRiseStart + expanded::kFishRiseFrames);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kSwimming);
    EXPECT_NEAR(FishHeight(), expanded::FishHover(fish::kNonky, 19.0f), 0.01f);
}

TEST_F(FishSummon, WithNoMonsterItCirclesToan) {
    CallAndRise();
    float least = 1e9f, most = 0.0f;
    for (int frame = 0; frame < 900; frame++) {
        Steps(1);
        if (frame >= 600) {
            float at[3];
            expanded::SummonedFishAt(at);
            float out = std::hypot(at[0], at[2]);
            least = std::min(least, out);
            most = std::max(most, out);
        }
    }
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kSwimming);
    EXPECT_GT(least, expanded::kFishCircleRadius * 0.5f);
    EXPECT_LT(most, expanded::kFishCircleRadius * 1.5f);
}

TEST_F(FishSummon, ItStrikesTheNearestMonsterAtTheWeaponsAttackTimesItsMultiplier) {
    Stand(0, 0.0f, 60.0f);
    CallAndRise();
    for (int frame = 0; frame < 600 && expanded::FishSummonState() == FishSummonPhase::kSwimming; frame++) {
        Steps(1);
    }
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kGoing);
    std::vector<COLLISION_HIT *> hits = Planted();
    ASSERT_EQ(hits.size(), 1u);
    EXPECT_EQ(hits[0]->damage, static_cast<int>(std::nearbyint(100.0 * 25.0 / 14.0)));
    EXPECT_EQ(hits[0]->flags, 1); // Fire, element_tbl's first
}

TEST_F(FishSummon, ItHoversAsItRisesThenCruisesRoundToan) {
    Call();
    EXPECT_EQ(expanded::SummonedFishSwim(), expanded::kSwimHover);
    Steps(expanded::kFishRiseStart + expanded::kFishRiseFrames + 1);
    EXPECT_EQ(expanded::SummonedFishSwim(), expanded::kSwimCruise);
}

TEST_F(FishSummon, ItChasesAMonster) {
    CallAndRise();
    Steps(1);
    Stand(0, 0.0f, 100.0f);
    Steps(1);
    EXPECT_EQ(expanded::SummonedFishSwim(), expanded::kSwimChase);
}

TEST_F(FishSummon, AFastOrSlowKindSwimsAndCirclesAtItsPace) {
    for (int kind : {fish::kKaiji, fish::kUmadakara, fish::kTarton}) {
        expanded::FishSummonReset();
        expanded::FloorCharactersClear();
        for (SV_FISH_DATA &record : SaveData->GetFishingRanks()) {
            record = {-1, 0.0f, 0.0f, 0.0f};
        }
        SaveData->SetFishingRank(kind, 150.0f);
        CallAndRise();
        ASSERT_EQ(expanded::SummonedFishKind(), kind);
        float before[3], after[3], most = 0.0f;
        for (int frame = 0; frame < 900; frame++) {
            expanded::SummonedFishAt(before);
            Steps(1);
            expanded::SummonedFishAt(after);
            most = std::max(most, std::hypot(after[0], after[2]));
        }
        EXPECT_NEAR(std::hypot(after[0] - before[0], after[1] - before[1], after[2] - before[2]),
                    expanded::kFishSwimSpeed * expanded::FishSwimPace(kind), 0.01f);
        EXPECT_LT(most, expanded::kFishCircleRadius * 1.5f) << kind;
        Steps(expanded::kFishLifeFrames);
    }
}

TEST_F(FishSummon, AGiantStaysOverTheFloorAndStillStrikesALowMonster) {
    for (SV_FISH_DATA &record : SaveData->GetFishingRanks()) {
        record = {-1, 0.0f, 0.0f, 0.0f};
    }
    SaveData->SetFishingRank(fish::kBaronGarayan, 450.0f);
    Stand(0, 0.0f, 110.0f);
    floor_.unit().effect[0].position[0][1] = 2.0f;
    floor_.unit().effect[0].radius[0] = 1.0f;
    CallAndRise();
    EXPECT_NEAR(FishHeight(), expanded::FishHover(fish::kBaronGarayan, 45.0f), 0.01f);
    for (int frame = 0; frame < 600 && expanded::FishSummonState() == FishSummonPhase::kSwimming; frame++) {
        EXPECT_GE(FishHeight(), expanded::FishLeastHeight(fish::kBaronGarayan, 45.0f) - 0.01f);
        Steps(1);
    }
    EXPECT_EQ(Planted().size(), 1u);
}

// A monster's shot of radius 1 flying from from by step a frame, tested against the fish.
SHOT_COLLISION_RESULT Fly(const float (&from)[3], const float (&step)[3], int target = 1, int phase = 1) {
    static CSHOT_EFFECT shot;
    BT_SHOT_EFFECT      data = {};
    data.target = target;
    data.radius[1] = 1.0f;
    shot.effect_data = &data;
    shot.phase[0] = phase;
    std::copy(step, step + 3, shot.velocity[0]);
    float hit[4] = {};
    auto  result = expanded::FishSummonShot(shot, 0, SHOT_COLLISION_NONE, hit, from);
    shot.effect_data = nullptr;
    if (result == SHOT_COLLISION_MAP) {
        EXPECT_FLOAT_EQ(hit[2], from[2]); // stopped where it was
    }
    return result;
}

TEST_F(FishSummon, AMonstersShotStopsAtTheFishAndSendsItOff) {
    CallAndRise();
    float at[3];
    expanded::SummonedFishAt(at);
    EXPECT_EQ(Fly({at[0], at[1] + 30.0f, at[2]}, {0.0f, 0.0f, -2.0f}), SHOT_COLLISION_NONE); // over it
    EXPECT_EQ(Fly({at[0], at[1], at[2] + 40.0f}, {0.0f, 0.0f, -2.0f}), SHOT_COLLISION_NONE); // not there yet
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kSwimming);
    // A fast one, past the fish by the end of its step.
    EXPECT_EQ(Fly({at[0] + 30.0f, at[1], at[2]}, {-60.0f, 0.0f, 0.0f}), SHOT_COLLISION_MAP);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kGoing);
    EXPECT_EQ(Fly({at[0] + 2.0f, at[1], at[2]}, {-2.0f, 0.0f, 0.0f}), SHOT_COLLISION_NONE); // it stops one shot
    EXPECT_TRUE(Planted().empty());
    Steps(expanded::kDiscShrinkFrames);
    EXPECT_EQ(expanded::FishSummonCount(), 0);
}

TEST_F(FishSummon, OnlyAMonstersShotInFlightSendsItOff) {
    CallAndRise();
    float at[3];
    expanded::SummonedFishAt(at);
    EXPECT_EQ(Fly({at[0], at[1], at[2]}, {0.0f, 0.0f, 2.0f}, 2), SHOT_COLLISION_NONE);    // the player's
    EXPECT_EQ(Fly({at[0], at[1], at[2]}, {0.0f, 0.0f, 2.0f}, 1, 2), SHOT_COLLISION_NONE); // one bursting
    EXPECT_EQ(Fly({at[0], at[1], at[2]}, {0.0f, 0.0f, 0.0f}), SHOT_COLLISION_NONE);       // one that stands
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kSwimming);
}

TEST_F(FishSummon, AShotSendsOffOnlyTheFishItMeets) {
    wielding_.weapon().item_no = ITEM_WEAPON_MARDAN_TWEI;
    CallAndRise();
    Steps(60);
    CallAndRise();
    ASSERT_EQ(expanded::FishSummonCount(), 2);
    float at[3];
    expanded::SummonedFishAt(at, 1);
    EXPECT_EQ(Fly({at[0], at[1] + 12.0f, at[2]}, {0.0f, -10.0f, 0.0f}), SHOT_COLLISION_MAP);
    EXPECT_EQ(expanded::FishSummonState(0), FishSummonPhase::kSwimming);
    EXPECT_EQ(expanded::FishSummonState(1), FishSummonPhase::kGoing);
}

TEST_F(FishSummon, StruckItFadesAndItsDiscShrinksAway) {
    Stand(0, 0.0f, 60.0f);
    CallAndRise();
    while (expanded::FishSummonState() == FishSummonPhase::kSwimming) {
        Steps(1);
    }
    Steps(expanded::kDiscShrinkFrames - 1);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kGoing);
    Steps(1);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kIdle);
}

TEST_F(FishSummon, NoSecondFishWhileOneIsUp) {
    Call();
    float at[3];
    expanded::SummonedFishAt(at);
    Call();
    float again[3];
    expanded::SummonedFishAt(again);
    EXPECT_EQ(loaded.size(), 1u);
    EXPECT_NE(expanded::FishSummonState(), FishSummonPhase::kIdle);
    EXPECT_GT(again[1], at[1]); // the first rose on, not called again
}

TEST_F(FishSummon, ItGoesOnItsOwnAfterTwentySeconds) {
    CallAndRise();
    Steps(expanded::kFishLifeFrames - (expanded::kFishRiseStart + expanded::kFishRiseFrames) - 2);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kSwimming);
    Steps(2);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kGoing);
}

TEST_F(FishSummon, PuttingTheSwordAwayTakesItDown) {
    Call();
    wielding_.weapon().item_no = ITEM_WEAPON_DAGGER;
    Steps(1);
    EXPECT_EQ(expanded::FishSummonState(), FishSummonPhase::kIdle);
}

// ---- Super Steve ----

// Xiao out with Super Steve carrying a Mardan sword's SynthSphere.
template <int kSword>
class FishSummonBySteve : public FishSummon {
protected:
    FishSummonBySteve() : FishSummon(CHARA_XIAO, ITEM_WEAPON_SUPER_STEVE, kSword) {}
};

using FishSummonBySuperSteve = FishSummonBySteve<ITEM_WEAPON_MARDAN_EINS>;
using FishSummonBySuperSteveArise = FishSummonBySteve<ITEM_WEAPON_ARISE_MARDAN>;

TEST_F(FishSummonBySuperSteve, XiaosGuardCallsAFishThatStrikesAtStevesAttack) {
    Stand(0, 0.0f, 60.0f);
    CallAndRise();
    EXPECT_EQ(expanded::SummonedFishKind(), fish::kNonky);
    EXPECT_TRUE(ripples::RipplesPlaying());
    for (int frame = 0; frame < 600 && expanded::FishSummonState() == FishSummonPhase::kSwimming; frame++) {
        Steps(1);
    }
    std::vector<COLLISION_HIT *> hits = Planted();
    ASSERT_EQ(hits.size(), 1u);
    EXPECT_EQ(hits[0]->damage, static_cast<int>(std::nearbyint(100.0 * 25.0 / 14.0)));
}

TEST_F(FishSummonBySuperSteve, OneAtATime) {
    for (int call = 0; call < 2; call++) {
        Call();
        Steps(1);
    }
    EXPECT_EQ(expanded::FishSummonCount(), 1);
}

TEST_F(FishSummonBySuperSteve, TakingTheSphereOffSendsItOff) {
    Call();
    for (ATTACH_LIST &attach : wielding_.weapon().attach) {
        attach.item_no = -1;
    }
    Steps(1);
    EXPECT_EQ(expanded::FishSummonCount(), 0);
}

TEST_F(FishSummonBySuperSteveArise, ThreeAtOnce) {
    for (int call = 0; call < 4; call++) {
        Call();
        Steps(1);
    }
    EXPECT_EQ(expanded::FishSummonCount(), 3);
}

} // namespace
