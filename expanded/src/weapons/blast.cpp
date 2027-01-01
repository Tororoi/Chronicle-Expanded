#include "expanded/weapons/blast.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/core/random.hpp"
#include "expanded/dungeon/collision_hits.hpp"
#include "expanded/dungeon/own_sounds.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/enemies/monster_queries.hpp"
#include "expanded/weapons/hit_marks.hpp"
#include "expanded/weapons/weapon_hit.hpp"
#include "gamepad.hpp"
#include "itembombeffect.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "motionmodel.hpp"
#include "snd.hpp"
#include "userstatus.hpp"

namespace expanded {

namespace {

// The monster each blast record was planted on, and where (a record the blast has since let go of is somewhere else).
struct Aimed {
    int   monster = -1;
    float at[3] = {};
};

Aimed aimed[kHitRecords];

// The game's own rumbles on the big motor, as BtCheckDamageProc gives the player: a knockdown blow, and a lighter hit.
constexpr int kRumbleMotor = 1;
constexpr int kKnockdownStrength = 0xE6;
constexpr int kKnockdownFrames = 22;
constexpr int kLightStrength = 0xDC;
constexpr int kLightFrames = 12;

} // namespace

float BlastDistance(const CMonstorUnit &unit, int monster, const float *point) {
    const MONSTOR_EFFECT_STATE &body = unit.effect[monster];
    float                       nearest = -1.0f;
    for (int i = 0; i < kMonsterSpheres; i++) {
        if (body.timer[i] == 0) {
            continue;
        }
        float edge = std::max(0.0f, std::hypot(body.position[i][0] - point[0], body.position[i][2] - point[2]) - body.radius[i]);
        if (nearest < 0.0f || edge < nearest) {
            nearest = edge;
        }
    }
    if (nearest >= 0.0f) {
        return nearest;
    }
    // No spheres yet: its root.
    sceVu0FVECTOR position;
    const_cast<CMonstorUnit &>(unit).chara[monster][0].GetPosition(position);
    return std::hypot(position[0] - point[0], position[2] - point[2]);
}

void RumbleBlast(BlastRumble rumble) {
    if (rumble == BlastRumble::kKnockdown) {
        GamePad.SetVibration(kRumbleMotor, kKnockdownStrength, kKnockdownFrames);
    } else {
        GamePad.SetVibration(kRumbleMotor, kLightStrength, kLightFrames);
    }
}

float BlastThrowSpeed(float distance, float edge) {
    float left = std::max(0.0f, edge - distance);
    return std::min(kBlastThrowMost, std::sqrt(2.0f * kBlastKick.decay * left));
}

int PlantBlast(CMonstorUnit &unit, const float *point, int attack, const BlastOptions &options) {
    if (NowColData == nullptr) {
        return 0;
    }
    if (options.rumble) {
        RumbleBlast(BlastRumble::kKnockdown);
    }
    int reached = 0;
    for (int monster = 0; monster < kFloorMonsters; monster++) {
        const MONSTOR &live = unit.monster[monster];
        if (monster == options.except || (options.spared >> monster & 1) != 0 || !MonsterInPlay(live)) {
            continue;
        }
        float distance = BlastDistance(unit, monster, point);
        float times = 0.0f;
        for (const BlastStep &step : kBlastFalloff) {
            if (distance <= step.reach * options.reach) {
                times = step.times;
            }
        }
        if (options.flat && times > 0.0f) {
            times = kBlastFalloff[0].times;
        }
        if (times <= 0.0f || !HitRecordFree(*NowColData)) {
            continue;
        }
        sceVu0FVECTOR centre;
        unit.chara[monster][0].GetPosition(centre);
        centre[1] += unit.chara[monster][0].body_height * 0.5f;
        int            damage = std::max(1, static_cast<int>(std::lround(attack * times * options.damage)));
        COLLISION_HIT &record = *PlantWeaponHit(centre, damage, kBlastHitLife, std::max(10.0f, unit.chara[monster][0].body_height));
        if (int index = static_cast<int>(&record - NowColData->hit); index >= 0 && index < kHitRecords) {
            aimed[index] = {
                monster, {record.pos[0], record.pos[1], record.pos[2]}
            };
        }
        record.weapon_flags |= options.mark;
        if (!options.guardable) {
            record.weapon_flags |= kBlastMark;
        }
        if (options.element >= 0) {
            // CheckDmg takes the hit's element, with the weapon's strength in that one, whichever is selected.
            record.flags = GetWeaponElementAttr(options.element);
        }
        bool  still = monster == options.still || live.knockback[2] <= 0.0f;
        float speed = still ? 0.0f : kBlastKick.speed * options.kick;
        if (!still && options.throw_to > 0.0f) {
            speed = BlastThrowSpeed(distance, options.throw_to);
        }
        // The throw is away from the blast; one centred on the monster itself has no away, so it goes a random way.
        sceVu0FVECTOR origin = {point[0], point[1], point[2], 1.0f};
        sceVu0FVECTOR at;
        unit.chara[monster][0].GetPosition(at);
        if (std::hypot(at[0] - point[0], at[2] - point[2]) < kBlastCentred) {
            float angle = static_cast<float>(ModRoll(360)) * std::numbers::pi_v<float> / 180.0f;
            origin[0] = at[0] - std::sin(angle);
            origin[2] = at[2] - std::cos(angle);
        }
        NowColData->SetKickBack(origin, speed, kBlastKick.decay, 2);
        reached++;
    }
    return reached;
}

namespace {

// The opening's explosion bank, program 40: note 67 is the big explosion with the long tail. Shipwreck's monster bank,
// program 77: note 25 is the Pirate's Chariot's cannon.
constexpr OwnSound kToanSound = {"opdat/norn2/majin.pak", "o03b_i.hd", 40, 67, 108};
constexpr OwnSound kSteveSound = {"sound/set/snd102.snd", "d03a_g.hd", 77, 25, 66};

// Read with the first floor, not as the first blast goes off.
[[maybe_unused]] const bool kRegistered = (RegisterOwnSound(kToanSound), RegisterOwnSound(kSteveSound), true);

} // namespace

void PlayBlastSound(BlastSound sound) {
    const OwnSound *own = sound == BlastSound::kToan ? &kToanSound : sound == BlastSound::kSteve ? &kSteveSound
                                                                                                 : nullptr;
    if (own == nullptr || !PlayOwnSound(*own, true)) {
        SndSePlay(SE_EXPLOSION, -1, 0);
    }
}

void ShockRingAt(const float *point, float ring, float scale) {
    if (NowShockWave == nullptr) {
        return;
    }
    CShockWave *wave = NowShockWave;
    sceVu0CopyVector(wave->position, const_cast<float *>(point));
    wave->position[3] = 1.0f;
    // It grows from base out to base + expand.
    wave->base_radius = wave->expand_radius = ring * 0.5f;
    wave->radius = 0.0f;
    wave->expand_steps = 15.0f * scale;
    wave->phase = 0.0f;
    wave->alpha = 0.0f;
    wave->active = true;
}

bool ExplosionAt(const float *point, float scale, float ring, BlastSound sound) {
    if (NowBombEffect == nullptr) {
        return false;
    }
    for (int bomb = 0; bomb < 3; bomb++) {
        if (NowBombEffect[bomb].CheckBomb() != 0) {
            continue;
        }
        // SetBombEffect without its hit.
        NowBombEffect[bomb].SetBomb(const_cast<float *>(point), scale);
        PlayBlastSound(sound);
        if (ring > 0.0f) {
            ShockRingAt(point, ring, scale);
        }
        return true;
    }
    return false;
}

bool BlastAimedElsewhere(int monster, const COLLISION_HIT &hit) {
    int index = NowColData != nullptr ? static_cast<int>(&hit - NowColData->hit) : -1;
    if (index < 0 || index >= kHitRecords || aimed[index].monster < 0) {
        return false;
    }
    const Aimed &record = aimed[index];
    bool         same = record.at[0] == hit.pos[0] && record.at[1] == hit.pos[1] && record.at[2] == hit.pos[2];
    return same && record.monster != monster;
}

int BlastHitFound(const CMonstorUnit &unit, int monster, int sphere, int hit) {
    const MONSTOR_EFFECT_STATE &body = unit.effect[monster];
    float                       at[4] = {body.position[sphere][0], body.position[sphere][1], body.position[sphere][2], 1.0f};
    int                         passed[kHitRecords];
    int                         count = 0;
    while (hit != -1 && BlastAimedElsewhere(monster, NowColData->hit[hit])) {
        NowColData->active[hit] = 0; // out of the search, and back after it
        passed[count++] = hit;
        hit = NowColData->FindMonsterHit(at, body.radius[sphere]);
    }
    for (int i = 0; i < count; i++) {
        NowColData->active[passed[i]] = 1;
    }
    return hit;
}

bool BlastHit(const COLLISION_HIT &hit) {
    return (hit.weapon_flags & kBlastMark) != 0;
}

bool UngagaBlastHit(const COLLISION_HIT &hit) {
    return hit.owner == CHARA_UNGAGA && BlastHit(hit);
}

} // namespace expanded
