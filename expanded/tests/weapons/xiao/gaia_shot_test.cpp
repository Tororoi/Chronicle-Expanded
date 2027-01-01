#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "btactstatus.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/dungeon/collision_hits.hpp"
#include "expanded/dungeon/dungeon_hooks.hpp"
#include "expanded/dungeon/floor_height.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/monsters.hpp"
#include "expanded/weapons/charge.hpp"
#include "expanded/weapons/goro/gaia_hammer.hpp"
#include "expanded/weapons/kick_back.hpp"
#include "expanded/weapons/player_state.hpp"
#include "expanded/weapons/xiao/gaia_shot.hpp"
#include "framevu1.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "motionmodel.hpp"
#include "shot_effect.hpp"
#include "shot_effect_pack.hpp"
#include "test_support.hpp"
#include "userstatus.hpp"

namespace {

constexpr int kSlot = 3;

MOTION_INFO g_clips[3] = {};
CFrameVu1   g_roots[8];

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

bool FlatFloor(float, float, float from, float *ground) {
    *ground = 0.0f;
    return from >= 0.0f;
}

// Xiao out with Super Steve and sphere at the origin, on a flat floor, her pellet let go 10 up along +z.
class GaiaShot : public ::testing::Test {
protected:
    explicit GaiaShot(int sphere = ITEM_WEAPON_GAIA_HAMMER) : wielding_(ITEM_WEAPON_SUPER_STEVE, sphere) {}

    void SetUp() override {
        BtActStatus = {};
        floor_.status().cur_chara = CHARA_XIAO;
        std::copy(CharaMain.pos, CharaMain.pos + 3, saved_pos_);
        CharaMain.SetPosition(0.0f, 0.0f, 0.0f);
        saved_pack_ = NowShotEffect;
        for (CSHOT_EFFECT &effect : pack_->effect) {
            effect.Initialize();
        }
        NowShotEffect = pack_.get();
        expanded::SetShotEffectLoader(FakeLoad);
        expanded::ShotEffectsClear();
        expanded::SetFloorSearch(FlatFloor);
        expanded::GaiaShotReset();
        saved_hits_ = NowColData;
        NowColData = hits_.get();
        *hits_ = CCollisionData{};
        shots_->pos[kSlot][1] = 10.0f;
        shots_->vector[kSlot][2] = 5.0f;
        shots_->damage[kSlot] = 100;
        shots_->life[kSlot] = 120;
        shots_->size[kSlot] = 1.0f;
        shots_->used[kSlot] = 1;
    }

    void TearDown() override {
        expanded::GaiaShotReset();
        expanded::SetFloorSearch(nullptr);
        expanded::ShotEffectsClear();
        expanded::SetShotEffectLoader(nullptr);
        expanded::ChargedShotWear(1.0f); // the charged shot's mark, spent
        NowColData = saved_hits_;
        NowShotEffect = saved_pack_;
        CharaMain.SetPosition(saved_pos_[0], saved_pos_[1], saved_pos_[2]);
        BtActStatus = {};
    }

    // The shot held drawn for frames, then let go.
    void Shoot(int frames = expanded::kGaiaShotFrames) {
        BtActStatus.action_on = 1;
        BtActStatus.action_no = expanded::kXiaoHold;
        for (int i = 0; i < frames; i++) {
            expanded::GaiaShotStep();
        }
        BtActStatus.action_on = 0;
        expanded::GaiaShotFired(*shots_, kSlot);
    }

    // A step of the pellet's flight, as CSHOT::step makes it.
    void Fly() {
        expanded::GaiaShotFlying(*shots_, kSlot);
        for (int i = 0; i < 3; i++) {
            shots_->pos[kSlot][i] += shots_->vector[kSlot][i];
        }
    }

    void End(float x, float y, float z, bool struck) {
        const float point[4] = {x, y, z, 1.0f};
        std::copy(point, point + 3, shots_->pos[kSlot]);
        expanded::GaiaShotEnded(*shots_, kSlot, point, struck);
    }

    void Stand(int slot, float x, float z) {
        if (slot == 0) {
            floor_.SetUpModel(0, expanded::Monster::SKELETON_SOLDIER);
        }
        floor_.Spawn(slot, 0);
        MONSTOR &live = floor_.unit().monster[slot];
        live.state = 2;
        live.revealed = -1;
        live.knockback[2] = 1.0f;
        floor_.unit().chara[slot][0].frame = nullptr;
        floor_.unit().chara[slot][0].SetPosition(x, 0.0f, z);
        MONSTOR_EFFECT_STATE &body = floor_.unit().effect[slot];
        body.timer[0] = 1;
        body.position[0][0] = x;
        body.position[0][1] = 0.0f;
        body.position[0][2] = z;
        body.radius[0] = 2.0f;
    }

    std::vector<COLLISION_HIT> Planted() {
        std::vector<COLLISION_HIT> planted;
        for (int i = 0; i < expanded::kHitRecords; i++) {
            if (hits_->active[i] != 0) {
                planted.push_back(hits_->hit[i]);
            }
        }
        return planted;
    }

    static CSHOT_EFFECT &Effect(BT_SHOT_EFFECT *effect, int shots) {
        return *expanded::ShotEffectAt(expanded::EnterShotEffect(effect, shots));
    }

    expanded::test::TestFloor          floor_;
    expanded::test::Wielding           wielding_;
    std::unique_ptr<CSHOT>             shots_ = std::make_unique<CSHOT>();
    std::unique_ptr<CSHOT_EFFECT_PACK> pack_ = std::make_unique<CSHOT_EFFECT_PACK>();
    std::unique_ptr<CCollisionData>    hits_ = std::make_unique<CCollisionData>();
    CSHOT_EFFECT_PACK                 *saved_pack_ = nullptr;
    CCollisionData                    *saved_hits_ = nullptr;
    float                              saved_pos_[3] = {};
};

class GaiaShotWithAnother : public GaiaShot {
protected:
    GaiaShotWithAnother() : GaiaShot(ITEM_WEAPON_TURTLE_SHELL) {}
};

} // namespace

TEST_F(GaiaShot, TheBallLeavesAlongHerAimAndDrops) {
    Shoot();
    EXPECT_TRUE(expanded::GaiaShotBall(*shots_, kSlot));
    EXPECT_FALSE(expanded::PelletHurts(*shots_, kSlot)); // its shockwave is its hit
    EXPECT_FLOAT_EQ(shots_->vector[kSlot][1], 0.0f);
    EXPECT_FLOAT_EQ(shots_->vector[kSlot][2], 5.0f);
    float last = shots_->pos[kSlot][1];
    int   steps = 0;
    while (shots_->pos[kSlot][1] > 0.0f && steps++ < 200) {
        Fly();
        EXPECT_LT(shots_->pos[kSlot][1], last);
        last = shots_->pos[kSlot][1];
    }
    EXPECT_NEAR(shots_->pos[kSlot][2], 80.0f, 5.0f);
}

TEST_F(GaiaShot, OnTheFloorTheSmashsShockwaveStrikesAllInReach) {
    Stand(0, 0.0f, 50.0f + 15.0f);
    Stand(1, -21.0f, 50.0f);       // its body's edge 19 away
    Stand(2, 0.0f, 50.0f - 23.0f); // 21
    CSHOT_EFFECT &bursts = Effect(expanded::TremorEffect(), 1);
    CSHOT_EFFECT &balls = Effect(expanded::GaiaBallEffect(), 2);
    Shoot();
    EXPECT_EQ(balls.active[0], 1);
    EXPECT_FLOAT_EQ(shots_->size[kSlot], 0.0f); // the ball is the pellet
    End(0.0f, 0.0f, 50.0f, false);
    EXPECT_EQ(balls.active[0], 0);
    EXPECT_EQ(bursts.active[0], 1);
    EXPECT_FLOAT_EQ(bursts.chara[0].scale[0] * expanded::kTremorRing, expanded::kTremorReach);
    std::vector<COLLISION_HIT> hits = Planted();
    ASSERT_EQ(hits.size(), 2u);
    for (const COLLISION_HIT &hit : hits) {
        EXPECT_EQ(hit.damage, 100);
        EXPECT_FALSE(expanded::HitWearsWeapon(hit));
        EXPECT_FLOAT_EQ(hit.knockback_speed, expanded::kHeavyKickBack.speed);
        EXPECT_FLOAT_EQ(hit.knockback_origin[2], 50.0f);
    }
    EXPECT_FALSE(expanded::GaiaShotBall(*shots_, kSlot));
}

TEST_F(GaiaShot, OnAMonsterItGoesOffAlongTheFloorUnderIt) {
    Stand(0, 0.0f, 55.0f);
    CSHOT_EFFECT &bursts = Effect(expanded::TremorEffect(), 1);
    Shoot();
    End(0.0f, 9.0f, 50.0f, true);
    float at[4];
    bursts.chara[0].GetPosition(at);
    EXPECT_FLOAT_EQ(at[1], 0.0f);
    EXPECT_EQ(Planted().size(), 1u);
}

TEST_F(GaiaShot, AgainstAWallItOnlyBursts) {
    Stand(0, 0.0f, 50.0f);
    CSHOT_EFFECT &bursts = Effect(expanded::TremorEffect(), 1);
    CSHOT_EFFECT &balls = Effect(expanded::GaiaBallEffect(), 2);
    Shoot();
    End(0.0f, 12.0f, 50.0f, false);
    EXPECT_TRUE(Planted().empty());
    EXPECT_EQ(bursts.active[0], 0);
    EXPECT_EQ(balls.active[0], 1);
    EXPECT_EQ(balls.phase[0], 2); // the Earth Digger's own end
}

TEST_F(GaiaShot, AShotLetGoEarlyIsAPlainPellet) {
    Shoot(expanded::kGaiaShotFrames - 1);
    EXPECT_FALSE(expanded::GaiaShotBall(*shots_, kSlot));
    EXPECT_TRUE(expanded::PelletHurts(*shots_, kSlot));
    EXPECT_FLOAT_EQ(shots_->vector[kSlot][1], 0.0f);
    EXPECT_FLOAT_EQ(expanded::ChargedShotWear(1.0f), 1.0f);
    End(0.0f, 0.0f, 50.0f, false);
    EXPECT_TRUE(Planted().empty());
}

TEST_F(GaiaShot, ItCostsAChargedShotsWear) {
    Shoot();
    EXPECT_FLOAT_EQ(expanded::ChargedShotWear(1.0f), expanded::kChargedShotWear);
}

TEST_F(GaiaShotWithAnother, AnotherSphereHasNone) {
    Shoot();
    EXPECT_FALSE(expanded::GaiaShotBall(*shots_, kSlot));
}
