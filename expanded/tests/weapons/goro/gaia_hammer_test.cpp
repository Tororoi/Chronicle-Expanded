#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "btactstatus.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/dungeon/collision_hits.hpp"
#include "expanded/dungeon/dungeon_hooks.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/monsters.hpp"
#include "expanded/weapons/goro/big_hammer.hpp"
#include "expanded/weapons/goro/gaia_hammer.hpp"
#include "expanded/weapons/goro/smash_impact.hpp"
#include "expanded/weapons/kick_back.hpp"
#include "expanded/weapons/player_state.hpp"
#include "framevu1.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "motionmodel.hpp"
#include "shot_effect.hpp"
#include "shot_effect_pack.hpp"
#include "test_support.hpp"
#include "userstatus.hpp"

namespace {

MOTION_INFO g_clips[1] = {};
CFrameVu1   g_roots[1];

bool FakeLoad(CSHOT_EFFECT &effect, CDataAlloc2<1> &, BT_SHOT_EFFECT *description, int shots, const char *) {
    effect.Initialize();
    effect.effect_data = description;
    effect.slot_count = shots;
    for (int i = 0; i < shots; i++) {
        g_roots[i].Initialize();
        effect.chara[i].Initialize();
        effect.chara[i].frame = &g_roots[i];
        effect.chara[i].motion_type.motion_info = g_clips;
    }
    return true;
}

// Goro out with weapon_no, his smash's impact landing in slot 2 of his effect.
class Tremor : public ::testing::Test {
protected:
    explicit Tremor(int weapon_no = ITEM_WEAPON_GAIA_HAMMER) : wielding_(weapon_no) {}

    void SetUp() override {
        BtActStatus = {};
        floor_.status().cur_chara = CHARA_GORO;
        saved_weapon_ = NowWeapon;
        NowWeapon = &MainWeapon;
        saved_pack_ = NowShotEffect;
        for (CSHOT_EFFECT &effect : pack_->effect) {
            effect.Initialize();
        }
        NowShotEffect = pack_.get();
        expanded::SetShotEffectLoader(FakeLoad);
        expanded::ShotEffectsClear();
        expanded::BigHammerReset();
        expanded::SmashImpactReset();
        expanded::TremorReset();
        saved_hits_ = NowColData;
        NowColData = hits_.get();
        *hits_ = CCollisionData{};
    }

    void TearDown() override {
        expanded::BigHammerReset();
        expanded::SmashImpactReset();
        expanded::ShotEffectsClear();
        expanded::SetShotEffectLoader(nullptr);
        expanded::TremorReset();
        NowColData = saved_hits_;
        NowShotEffect = saved_pack_;
        NowWeapon = saved_weapon_;
        BtActStatus = {};
    }

    // The smash lands at (4, 1, 9); the size of the impact's own model after.
    float Land() {
        const float at[4] = {4.0f, 1.0f, 9.0f, 1.0f};
        impact_->active[2] = 1;
        impact_->chara[2].SetScale(1.0f, 1.0f, 1.0f);
        expanded::GaiaImpact(*impact_, 2, at);
        expanded::BigHammerImpact(*impact_, 2);
        return impact_->chara[2].scale[0];
    }

    // How far the impact's hit reaches.
    float Reach() {
        COLLISION_HIT hit{};
        hit.radius = expanded::kSmashReach;
        expanded::ShotEffectHitSet(*impact_, 2, hit);
        return hit.radius;
    }

    // A swing of 100 strikes the floor at (1, 0, 8).
    void Swing() {
        const float at[4] = {1.0f, 0.0f, 8.0f, 1.0f};
        expanded::GaiaSwing(at, 100);
    }

    // A Skeleton Soldier in slot at (x, height, z), its body a sphere 2 across its middle.
    void Stand(int slot, float x, float z, float height = 0.0f) {
        if (slot == 0) {
            floor_.SetUpModel(0, expanded::Monster::SKELETON_SOLDIER);
        }
        floor_.Spawn(slot, 0);
        MONSTOR &live = floor_.unit().monster[slot];
        live.state = 2;
        live.revealed = -1;
        live.knockback[2] = 1.0f;
        floor_.unit().chara[slot][0].frame = nullptr;
        floor_.unit().chara[slot][0].SetPosition(x, height, z);
        MONSTOR_EFFECT_STATE &body = floor_.unit().effect[slot];
        body.timer[0] = 1;
        body.position[0][0] = x;
        body.position[0][1] = height;
        body.position[0][2] = z;
        body.radius[0] = 2.0f;
    }

    // The hits planted.
    std::vector<COLLISION_HIT> Planted() {
        std::vector<COLLISION_HIT> planted;
        for (int i = 0; i < expanded::kHitRecords; i++) {
            if (hits_->active[i] != 0) {
                planted.push_back(hits_->hit[i]);
            }
        }
        return planted;
    }

    CSHOT_EFFECT &Bursts() { return *expanded::ShotEffectAt(expanded::EnterShotEffect(expanded::TremorEffect(), 1)); }

    expanded::test::TestFloor          floor_;
    expanded::test::Wielding           wielding_;
    std::unique_ptr<CSHOT_EFFECT_PACK> pack_ = std::make_unique<CSHOT_EFFECT_PACK>();
    std::unique_ptr<CSHOT_EFFECT>      impact_ = std::make_unique<CSHOT_EFFECT>();
    std::unique_ptr<CCollisionData>    hits_ = std::make_unique<CCollisionData>();
    CSHOT_EFFECT_PACK                 *saved_pack_ = nullptr;
    CCollisionData                    *saved_hits_ = nullptr;
    CCharacter                        *saved_weapon_ = nullptr;
};

class TremorWithMagicalHammer : public Tremor {
protected:
    TremorWithMagicalHammer() : Tremor(ITEM_WEAPON_MAGICAL_HAMMER) {}
};

} // namespace

TEST_F(Tremor, TheGolemsBurstTakesTheImpactsPlaceAndReachesFarther) {
    CSHOT_EFFECT &bursts = Bursts();
    EXPECT_FLOAT_EQ(Land(), 0.0f);
    EXPECT_FLOAT_EQ(Reach(), 20.0f);
    EXPECT_EQ(bursts.active[0], 1);
    float at[4];
    bursts.chara[0].GetPosition(at);
    EXPECT_FLOAT_EQ(at[0], 4.0f);
    EXPECT_FLOAT_EQ(at[2], 9.0f);
    EXPECT_FLOAT_EQ(bursts.chara[0].scale[0] * expanded::kTremorRing, 20.0f); // its rings run out as far as it hits
}

TEST_F(Tremor, TheGrownHammerWidensBoth) {
    CSHOT_EFFECT &bursts = Bursts();
    BtActStatus.guard_mode = expanded::kGuardUp;
    for (int i = 0; i < expanded::kBigHammerGrowFrames; i++) {
        expanded::BigHammerStep();
    }
    EXPECT_FLOAT_EQ(Land(), 0.0f);
    EXPECT_FLOAT_EQ(Reach(), 30.0f);
    EXPECT_FLOAT_EQ(bursts.chara[0].scale[0] * expanded::kTremorRing, 30.0f);
}

TEST_F(Tremor, TheImpactsModelComesBackOnceItsSlotIsDone) {
    Bursts();
    Land();
    expanded::SmashImpactStep();
    EXPECT_FLOAT_EQ(impact_->chara[2].scale[0], 0.0f);
    impact_->active[2] = 0;
    expanded::SmashImpactStep();
    EXPECT_FLOAT_EQ(impact_->chara[2].scale[0], 1.0f);
    EXPECT_FLOAT_EQ(Reach(), expanded::kSmashReach);
}

TEST_F(Tremor, WithTheBurstNotLoadedTheSmashIsItsOwn) {
    EXPECT_FLOAT_EQ(Land(), 1.0f);
    EXPECT_FLOAT_EQ(Reach(), expanded::kSmashReach);
}

TEST_F(TremorWithMagicalHammer, NoOtherHammerHasIt) {
    CSHOT_EFFECT &bursts = Bursts();
    EXPECT_FLOAT_EQ(Land(), 1.0f);
    EXPECT_FLOAT_EQ(Reach(), expanded::kSmashReach);
    EXPECT_EQ(bursts.active[0], 0);
}

TEST_F(Tremor, ASwingStrikesEveryMonsterInReachForItsFullDamageOnce) {
    Stand(0, 1.0f, 8.0f + 16.0f); // its body's edge 14 away
    Stand(1, 1.0f - 10.0f, 8.0f);
    Stand(2, 1.0f, 8.0f + 18.0f); // 16
    CSHOT_EFFECT &bursts = Bursts();
    Swing();
    Swing(); // the same landing
    std::vector<COLLISION_HIT> hits = Planted();
    ASSERT_EQ(hits.size(), 2u);
    for (const COLLISION_HIT &hit : hits) {
        EXPECT_EQ(hit.damage, 100);
        EXPECT_EQ(hit.owner, CHARA_GORO);
        EXPECT_FALSE(expanded::HitWearsWeapon(hit));
        // Thrown from where the hammer landed, as the Baselard throws.
        EXPECT_FLOAT_EQ(hit.knockback_speed, expanded::kHeavyKickBack.speed);
        EXPECT_FLOAT_EQ(hit.knockback_decay, expanded::kHeavyKickBack.decay);
        EXPECT_FLOAT_EQ(hit.knockback_origin[0], 1.0f);
        EXPECT_FLOAT_EQ(hit.knockback_origin[2], 8.0f);
    }
    EXPECT_FLOAT_EQ(bursts.chara[0].scale[0] * expanded::kTremorRing, 15.0f);
    for (int i = 0; i < 60; i++) {
        expanded::TremorStep();
    }
    Swing(); // the next one
    EXPECT_EQ(Planted().size(), 4u);
}

TEST_F(Tremor, ASmashsPulseStrikesEveryMonsterInReach) {
    Stand(0, 4.0f + 15.0f, 9.0f);
    Stand(1, 4.0f - 21.0f, 9.0f); // its body's edge 19 away
    Stand(2, 4.0f, 9.0f + 23.0f); // 21
    Bursts();
    Land();
    // The pulse as the impact plants it (CSHOT_EFFECT::Step).
    COLLISION_HIT &pulse = hits_->hit[40];
    hits_->active[40] = 1;
    pulse = {};
    pulse.pos[0] = 4.0f + 15.0f; // on the first monster it touched: the shockwave is from where the hammer landed
    pulse.pos[2] = 9.0f;
    pulse.radius = expanded::kSmashReach;
    pulse.damage = 180;
    expanded::ShotEffectHitSet(*impact_, 2, pulse);
    EXPECT_EQ(hits_->active[40], 0);
    std::vector<COLLISION_HIT> hits = Planted();
    ASSERT_EQ(hits.size(), 2u);
    EXPECT_EQ(hits[0].damage, 180);
    EXPECT_EQ(hits[1].damage, 180);
    EXPECT_FLOAT_EQ(hits[0].knockback_origin[0], 4.0f);
    EXPECT_FLOAT_EQ(hits[0].knockback_origin[2], 9.0f);
}

TEST_F(Tremor, ANeighboursHitDoesNotHideAMonstersOwn) {
    Stand(0, 1.0f, 8.0f);
    Stand(1, 5.0f, 8.0f); // within the hit planted on the first
    Bursts();
    Swing();
    for (int i = 0; i < expanded::kHitRecords; i++) {
        hits_->hit[i].phase = hits_->hit[i].ready_phase; // a step on: the hits can be met
    }
    for (int monster : {0, 1}) {
        MONSTOR_EFFECT_STATE &body = floor_.unit().effect[monster];
        int                   found = hits_->FindMonsterHit(body.position[0], body.radius[0]);
        ASSERT_NE(found, -1);
        int own = expanded::MonsterHitFound(floor_.unit(), monster, 0, found);
        ASSERT_NE(own, -1);
        EXPECT_FLOAT_EQ(hits_->hit[own].pos[0], body.position[0][0]);
    }
    EXPECT_EQ(Planted().size(), 2u); // both still there
}

TEST_F(Tremor, AMonsterFarOverheadIsOutOfReach) {
    Stand(0, 1.0f, 8.0f, 25.0f);
    Bursts();
    Swing();
    EXPECT_TRUE(Planted().empty());
}

TEST_F(Tremor, OnlyTheChargeAttacksLastSwingThrows) {
    float head[4] = {0.0f, 10.0f, 12.0f, 1.0f}, goro[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    hits_->Set(head, 150, 1, 5.0f, 0.0f, 2, 2, 0, 0);
    COLLISION_HIT &hit = hits_->hit[hits_->now_hit];
    expanded::GaiaOverhead(head, goro, 470.0f); // still turning
    EXPECT_EQ(hit.knockback_mode, 0);
    expanded::GaiaOverhead(head, goro, 480.0f);
    EXPECT_EQ(hit.knockback_mode, expanded::kKnockbackFromOrigin);
    EXPECT_FLOAT_EQ(hit.knockback_speed, expanded::kHeavyKickBack.speed);
    EXPECT_FLOAT_EQ(hit.knockback_origin[2], 9.0f);
}

TEST_F(Tremor, EachLandingShakesMoreThanItsOwn) {
    Bursts();
    BtActStatus.camera_shake = 2.0f;
    Swing();
    EXPECT_FLOAT_EQ(BtActStatus.camera_shake, expanded::kTremorSwingShake.size);
    EXPECT_EQ(BtActStatus.camera_shake_frames, expanded::kTremorSwingShake.frames);
    BtActStatus.camera_shake = 8.0f;
    expanded::GaiaSmashFelt();
    EXPECT_FLOAT_EQ(BtActStatus.camera_shake, expanded::kTremorSmashShake.size);
}

TEST_F(TremorWithMagicalHammer, NoOtherHammersSwingHasIt) {
    BtActStatus.camera_shake = 2.0f;
    Swing();
    expanded::GaiaSmashFelt();
    EXPECT_TRUE(Planted().empty());
    EXPECT_FLOAT_EQ(BtActStatus.camera_shake, 2.0f);
}
