#include "expanded/weapons/xiao/gaia_shot.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>

#include "bt_shot_effect.hpp"
#include "character.hpp"
#include "dun/gameloop.hpp"
#include "expanded/dungeon/floor_height.hpp"
#include "expanded/dungeon/own_sounds.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/weapons/charge.hpp"
#include "expanded/weapons/goro/gaia_hammer.hpp"
#include "expanded/weapons/model_pellets.hpp"
#include "expanded/weapons/pellets.hpp"
#include "expanded/weapons/player_state.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "itemdata.hpp"
#include "shot_effect.hpp"
#include "userstatus.hpp"

namespace expanded {

namespace {

constexpr int   kBalls = 4; // in the air or bursting at once
constexpr float kOnFloor = 1.0f;
constexpr int   kBurstPhase = 2;

// The Earth Digger's: its flight, and the burst it ends in, put where it is wanted, no flight and no hit of its own.
// clang-format off
BT_SHOT_EFFECT ball = {"magic_isi", 0, 0, {}, {}, -1, 0, 0, 3, 2, {-1, 1, 2, -1}, -1, {0, 0}, 1.0f, 0, {-1, -1, -1, -1}};
// clang-format on

// The sound a Golem's fists land with (its floor's set, program 82).
constexpr OwnSound kLanding = {"sound/set/snd103.snd", "d04a_g.hd", 82, 26, 60};

[[maybe_unused]] const bool kRegistered =
    (RegisterWeaponShotEffect(ITEM_WEAPON_GAIA_HAMMER, WeaponShotForm::Sphere, &ball, kBalls), RegisterOwnSound(kLanding), true);

ShotCharge       charge{kGaiaShotFrames};
PelletSlots<int> damage; // each ball's
ModelPellets     balls(&ball, GaiaShotActive, 1.0f, nullptr, ModelPellets::Turn::Spin);

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(GaiaShotReset), true);

} // namespace

BT_SHOT_EFFECT *GaiaBallEffect() {
    return &ball;
}

bool GaiaShotActive() {
    return Playing(CHARA_XIAO) && SuperSteveSphere() == ITEM_WEAPON_GAIA_HAMMER;
}

void GaiaShotStep() {
    charge.Step(GaiaShotActive());
    balls.Step();
}

void GaiaShotFired(CSHOT &shots, int slot) {
    if (slot < 0 || slot >= kPelletSlots) {
        return;
    }
    damage.Drop(slot);
    if (!GaiaShotActive() || !charge.TakeCharged()) {
        return;
    }
    shots.life[slot] = kGaiaShotLife;
    damage.Keep(shots, slot, shots.damage[slot]);
    balls.Fired(shots, slot);
}

void GaiaShotFlying(CSHOT &shots, int slot) {
    if (GaiaShotBall(shots, slot)) {
        shots.vector[slot][1] -= kGaiaShotFall;
    }
}

void GaiaShotEnded(const CSHOT &shots, int slot, const float *point, bool struck) {
    balls.Ended(shots, slot);
    std::optional<int> hit = damage.Take(shots, slot);
    if (!hit) {
        return;
    }
    // A monster's point is its body's middle: the ball itself is short of it, so the throw is the way it flew.
    const float *met = struck ? shots.pos[slot] : point;
    float        at[4] = {met[0], met[1], met[2], 1.0f}, floor = 0.0f;
    bool         under = FloorUnder(at[0], at[2], at[1] + kOnFloor, &floor);
    if (struck || (under && at[1] - floor < kOnFloor)) {
        if (under && at[1] - floor <= kGaiaShotDrop) {
            at[1] = floor;
        }
        TremorAt(at, kTremorReach, *hit);
        if (!PlayOwnSound(kLanding, false)) {
            std::fprintf(stderr, "gaia shot: no sound, its bank is not loaded\n");
        }
        return;
    }
    if (CSHOT_EFFECT *effect = LoadedShotEffect(ShotEffectIndex(&ball))) {
        if (int burst = SpawnStill(*effect, at, 1, kBurstPhase); burst >= 0) {
            EnterShotPhase(*effect, burst, kBurstPhase);
        }
    }
}

bool GaiaShotBall(const CSHOT &shots, int slot) {
    return damage.Of(shots, slot) != nullptr;
}

void GaiaShotReset() {
    charge.Reset();
    damage.Clear();
    balls.Reset();
}

} // namespace expanded
