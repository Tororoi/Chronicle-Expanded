#include "expanded/weapons/goro/gaia_hammer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "bt_shot_effect.hpp"
#include "btactstatus.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/dungeon/collision_hits.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/weapons/blast.hpp"
#include "expanded/weapons/goro/big_hammer.hpp"
#include "expanded/weapons/goro/smash_impact.hpp"
#include "expanded/weapons/hit_marks.hpp"
#include "expanded/weapons/player_state.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "shot_effect.hpp"
#include "userstatus.hpp"

namespace expanded {

namespace {

// A landing's clip may still be playing as the next swing lands.
constexpr int kTremors = 2;
constexpr int kLandingSteps = 10;

float landed[3] = {};    // where the smash last landed: its impact plants its pulses on the monster it first touches
int   landing_steps = 0; // of kLandingSteps, left of the swing's landing

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(TremorReset), true);

// The Golem's, playing once where it is put, no flight and no hit.
// clang-format off
BT_SHOT_EFFECT tremor = {"g_wave1", 0, 0, {}, {}, -1, 0, 0, 3, 0, {0, -1, -1, -1}, -1, {0, 0}, 1.0f, 0, {-1, -1, -1, -1}};
// clang-format on

[[maybe_unused]] const bool kRegistered =
    (RegisterWeaponShotEffect(ITEM_WEAPON_GAIA_HAMMER, WeaponShotForm::Weapon, &tremor, kTremors),
     RegisterWeaponShotEffect(ITEM_WEAPON_GAIA_HAMMER, WeaponShotForm::Sphere, &tremor, kTremors), true);

// The burst at at, its rings out to reach times the hammer's size; false when it is not loaded or has no room.
bool Burst(const float *at, float reach) {
    int index = ShotEffectIndex(&tremor);
    if (index < 0) {
        std::fprintf(stderr, "gaia hammer: no burst, not loaded on this floor\n");
        return false;
    }
    CSHOT_EFFECT *bursts = ShotEffectAt(index);
    int           shot = SpawnStill(*bursts, at);
    if (shot < 0) {
        return false;
    }
    const float size = reach / kTremorRing * BigHammerScale();
    bursts->chara[shot].SetScale(size, size, size);
    return true;
}

// How far a monster's body is from a point: to the nearest edge of its hurt spheres, or -1 with none up.
float BodyDistance(const CMonstorUnit &unit, int monster, const float *at) {
    const MONSTOR_EFFECT_STATE &body = unit.effect[monster];
    float                       nearest = -1.0f;
    for (int i = 0; i < kMonsterSpheres; i++) {
        if (body.timer[i] == 0) {
            continue;
        }
        const float *sphere = body.position[i];
        float        edge = std::max(0.0f, std::hypot(sphere[0] - at[0], sphere[1] - at[1], sphere[2] - at[2]) - body.radius[i]);
        nearest = nearest < 0.0f ? edge : std::min(nearest, edge);
    }
    return nearest;
}

// A shockwave's pulse from at: a hit of damage on each monster within reach.
void Quake(const float *at, float reach, int damage) {
    if (NowMonstorUnit == nullptr) {
        return;
    }
    BlastOptions options;
    for (int monster = 0; monster < kFloorMonsters; monster++) {
        float distance = BodyDistance(*NowMonstorUnit, monster, at);
        if (distance < 0.0f || distance > reach) {
            options.spared |= MonsterBit(monster);
        }
    }
    options.reach = reach / kBlastFalloff[0].reach;
    options.flat = true;
    options.kick = kHeavyKickBack.speed / kBlastKick.speed; // the same fade
    options.guardable = true;
    options.rumble = false;
    options.element = NowWeaponHave->best_elem;
    options.mark = kTremorMark;
    PlantBlast(*NowMonstorUnit, at, damage, options);
}

void Felt(const TremorShake &shake) {
    BtActStatus.camera_shake = shake.size;
    BtActStatus.camera_shake_decay = shake.decay;
    BtActStatus.camera_shake_frames = shake.frames;
    RumbleBlast(BlastRumble::kLight);
}

} // namespace

bool GaiaHammerWielded() {
    return Playing(CHARA_GORO) && WeaponWielded(ITEM_WEAPON_GAIA_HAMMER);
}

BT_SHOT_EFFECT *TremorEffect() {
    return &tremor;
}

void GaiaImpact(CSHOT_EFFECT &effect, int slot, const float *at) {
    if (GaiaHammerWielded() && slot >= 0 && Burst(at, kTremorReach)) {
        HideSmashImpact(effect, slot, kTremorReach);
        std::copy(at, at + 3, landed);
    }
}

void GaiaSmashFelt() {
    if (GaiaHammerWielded()) {
        Felt(kTremorSmashShake);
    }
}

void GaiaOverhead(const float *head, const float *goro, float time) {
    if (!GaiaHammerWielded() || time < kOverheadFrom || NowColData == nullptr) {
        return;
    }
    float lands[4] = {goro[0] + (head[0] - goro[0]) * kOverheadLands, goro[1], goro[2] + (head[2] - goro[2]) * kOverheadLands, 1.0f};
    NowColData->SetKickBack(lands, kHeavyKickBack.speed, kHeavyKickBack.decay, kKnockbackFromOrigin);
}

void GaiaSwing(const float *at, int damage) {
    // The landing can last more than a step of the swing's motion: one shockwave.
    if (!GaiaHammerWielded() || landing_steps > 0) {
        return;
    }
    landing_steps = kLandingSteps;
    Burst(at, kTremorSwingReach);
    Felt(kTremorSwingShake);
    Quake(at, kTremorSwingReach * BigHammerScale(), damage);
}

void TremorPulse(const CSHOT_EFFECT &effect, int slot, COLLISION_HIT &hit) {
    int index = NowColData != nullptr ? static_cast<int>(&hit - NowColData->hit) : -1;
    if (!GaiaHammerWielded() || !SmashImpactHidden(effect, slot) || index < 0 || index >= kHitRecords) {
        return;
    }
    COLLISION_HIT pulse = hit;
    NowColData->active[index] = 0; // the one hit, met by the first monster alone
    Quake(landed, pulse.radius, pulse.damage);
}

void TremorAt(const float *at, float reach, int damage) {
    Burst(at, reach);
    Felt(kTremorSmashShake);
    Quake(at, reach * BigHammerScale(), damage);
}

void TremorStep() {
    landing_steps = std::max(0, landing_steps - 1);
}

void TremorReset() {
    landing_steps = 0;
}

bool TremorHit(const COLLISION_HIT &hit) {
    return (hit.weapon_flags & kTremorMark) != 0;
}

} // namespace expanded
