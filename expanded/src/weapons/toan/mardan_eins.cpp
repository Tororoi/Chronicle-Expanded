#include "expanded/weapons/toan/mardan_eins.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <format>
#include <iterator>
#include <string>
#include <vector>

#include "bt_shot_effect.hpp"
#include "character.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/debug/event_log.hpp"
#include "expanded/dungeon/collision_hits.hpp"
#include "expanded/dungeon/floor_characters.hpp"
#include "expanded/dungeon/floor_height.hpp"
#include "expanded/dungeon/glow_sprite.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/enemies/monster_queries.hpp"
#include "expanded/town/fish_kinds.hpp"
#include "expanded/town/ika_lights.hpp"
#include "expanded/weapons/charge.hpp"
#include "expanded/weapons/homing.hpp"
#include "expanded/weapons/player_state.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "expanded/weapons/toan/mardan_eins/ripples.hpp"
#include "expanded/weapons/weapon_hit.hpp"
#include "fish.hpp"
#include "gamepad.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "savedata.hpp"
#include "shot_effect.hpp"
#include "userstatus.hpp"

namespace expanded {

namespace {

using namespace mardan_eins;

constexpr float       kRampPeak = 0.5f;          // the cyan at the end of the charge, of kChargeColour (the Solar Flash's)
constexpr float       kFloorAbove = 20.0f;       // the floor under a spot: the highest at or below this over the height asked
constexpr float       kCircleLead = 40.0f;       // circling, the fish heads for the point on the circle this many degrees on
constexpr float       kLiftSpeed = 0.5f;         // the most a fish is lifted a frame to keep over a rising floor
constexpr float       kDiscBehind = 0.3f;        // the disc sits this much of the fish's length behind it, from the camera
constexpr float       kDiscPull = 0.6f;          // and is tested against depth this much of it nearer, for the floor not to cut it
constexpr float       kLeastHitRadius = 6.0f;    // a strike's hit, at least this wide
constexpr const char *kFishCfg = "info.cfg";     // the angling model's
constexpr int         kLoop = 0, kFromStart = 4; // SetMotion: loops, blending from the motion before; at once, from its first frame
constexpr float       kDegree = 3.14159265f / 180.0f;

// Each kind's commonest texture shade (8 is no fish), brightened until its brightest channel is full.
constexpr std::array<std::uint8_t, 3> kGlows[fish::kKindCount] = {
    {255, 113, 32 }, // Bobo
    {253, 255, 225}, // Gobbler
    {255, 201, 67 }, // Nonky
    {182, 211, 255}, // Kaiji
    {243, 255, 206}, // Baku Baku
    {100, 50,  255}, // Mardan Garayan
    {228, 252, 255}, // Gummy
    {216, 255, 96 }, // Niler
    {0,   0,   0  },
    {255, 142, 77 }, // Umadakara
    {193, 255, 186}, // Tarton
    {149, 255, 46 }, // Piccoly
    {248, 255, 243}, // Bon
    {238, 255, 233}, // Hamahama
    {231, 248, 255}, // Negie
    {255, 168, 111}, // Den
    {255, 207, 161}, // Heela
    {255, 235, 223}, // Baron Garayan
    {241, 241, 255}, // Manbo
    {255, 80,  64 }, // Opah
    {255, 175, 123}, // Flap Flap
    {106, 169, 255}, // Pupfish
    {255, 212, 189}, // Ika
    {105, 132, 255}, // Tuna
    {246, 255, 115}, // Moon Ray
    {255, 225, 195}, // Skeleton Garayan
};

// Each kind's body from its mouth over its swims (8 is no fish), in its model's units: how far above it the middle of its
// side silhouette is, how far below it the body reaches at its lowest, and half the height of the body along most of its length.
struct FishBody {
    float middle, below, half;
};

constexpr FishBody kBodies[fish::kKindCount] = {
    {2.02f,  3.0f,  3.5f}, // Bobo
    {-0.92f, 5.3f,  2.5f}, // Gobbler
    {2.62f,  3.9f,  4.1f}, // Nonky
    {2.04f,  7.2f,  3.9f}, // Kaiji
    {-1.02f, 8.0f,  4.3f}, // Baku Baku
    {0.92f,  6.6f,  4.1f}, // Mardan Garayan
    {-0.48f, 5.0f,  2.2f}, // Gummy
    {1.49f,  5.7f,  4.6f}, // Niler
    {0.00f,  0.0f,  0.0f},
    {1.61f,  2.6f,  2.1f}, // Umadakara
    {1.50f,  5.8f,  4.1f}, // Tarton
    {2.28f,  5.9f,  3.0f}, // Piccoly
    {0.52f,  5.1f,  3.8f}, // Bon
    {0.83f,  2.8f,  1.7f}, // Hamahama
    {-0.45f, 9.4f,  1.8f}, // Negie
    {0.76f,  4.3f,  2.0f}, // Den
    {-0.37f, 6.4f,  1.8f}, // Heela
    {0.96f,  8.1f,  4.2f}, // Baron Garayan
    {0.0f,   4.4f,  3.7f}, // Manbo, lying on its side
    {-0.75f, 11.1f, 3.7f}, // Opah
    {0.45f,  4.2f,  1.1f}, // Flap Flap
    {0.48f,  4.3f,  2.4f}, // Pupfish
    {0.03f,  2.5f,  1.3f}, // Ika
    {-0.10f, 4.1f,  2.3f}, // Tuna
    {0.27f,  2.4f,  0.9f}, // Moon Ray
    {0.60f,  5.3f,  3.9f}, // Skeleton Garayan
};

// One fish called up.
struct Summon {
    FishSummonPhase             phase = FishSummonPhase::kIdle;
    CCharacter                 *model = nullptr;
    int                         kind = -1;
    float                       size = 0.0f;
    float                       scale = 1.0f;
    float                       at[3] = {};
    float                       heading[3] = {0.0f, 0.0f, 1.0f};
    float                       ground = 0.0f;
    int                         age = 0;   // frames since the summon
    int                         going = 0; // frames since it struck or was spent
    float                       alpha = 1.0f;
    float                       disc = 1.0f;
    std::array<std::uint8_t, 3> glow = {};
};

Summon summons[kMostFish];

// Who calls them, and with which sword.
struct Caller {
    int       chara = -1; // -1: no wielder
    int       sword = -1;
    GuardHold guard; // latched once it calls one, until R1 is let go
};

Caller caller;

// The swords that call fish, and how many each has up at once.
struct FishSword {
    int item, fish;
};

constexpr FishSword kSwords[] = {
    {ITEM_WEAPON_MARDAN_EINS,  1        },
    {ITEM_WEAPON_MARDAN_TWEI,  2        },
    {ITEM_WEAPON_ARISE_MARDAN, kMostFish},
};

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(FishSummonReset), true);

[[maybe_unused]] const bool kRegistered =
    (std::ranges::for_each(kSwords,
                           [](const FishSword &sword) {
                               for (WeaponShotForm form : {WeaponShotForm::Weapon, WeaponShotForm::Sphere}) {
                                   RegisterWeaponShotEffect(sword.item, form, RipplesEffect(), kRipplesShots, kRipplesFile);
                               }
                           }),
     true);

bool ControllerGuard() {
    return GamePad.On(PAD_R1) != 0;
}

SummonButtonHeld guard_button = ControllerGuard;

SummonKindRoll kind_roll = ModRoll;

bool Up(const Summon &summon) {
    return summon.phase != FishSummonPhase::kIdle;
}

// The first place free for another fish with the sword in hand, or null.
Summon *Free() {
    if (std::ranges::count_if(summons, Up) >= FishSummonLimit(caller.sword)) {
        return nullptr;
    }
    auto free = std::ranges::find_if_not(summons, Up);
    return free != std::end(summons) ? &*free : nullptr;
}

// The kind's model that no fish up is drawn with: two of a kind need one each.
CCharacter *FreeModel(const char *pack) {
    for (int copy = 0; copy < kMostFish; copy++) {
        CCharacter *model = copy == 0 ? EnterFloorCharacter(pack, kFishCfg) : EnterFloorCopy(pack, kFishCfg, copy);
        if (model == nullptr || std::ranges::none_of(summons, [&](const Summon &other) { return Up(other) && other.model == model; })) {
            return model;
        }
    }
    return nullptr;
}

float Ground(float x, float z, float from, float fallback) {
    float ground = fallback;
    return FloorUnder(x, z, from + kFloorAbove, &ground) ? ground : fallback;
}

// The kinds the records hold a catch of that have a model, each once.
std::vector<int> CaughtKinds() {
    std::vector<int> kinds;
    if (SaveData == nullptr) {
        return kinds;
    }
    for (int kind = 0; kind < fish::kKindCount; kind++) {
        if (GetFishFileName(kind) != nullptr && kind != 8 && BestCatchSize(SaveData->GetFishingRanks(), kind) > 0.0f) {
            kinds.push_back(kind);
        }
    }
    return kinds;
}

void Pose(const Summon &summon) {
    if (summon.model == nullptr) {
        return;
    }
    float rotation[3];
    FishRotation(summon.heading, FishDrifts(summon.kind) ? 90.0f * kDegree : 0.0f, rotation);
    // The model lies along its own +z, its mouth at its root and its tail model_size behind: the root goes half the
    // fish's length ahead of its middle.
    float ahead = summon.size / 2.0f;
    summon.model->SetPosition(summon.at[0] + summon.heading[0] * ahead, summon.at[1] + summon.heading[1] * ahead,
                              summon.at[2] + summon.heading[2] * ahead);
    summon.model->SetRotation(rotation[0], rotation[1], rotation[2]);
    summon.model->SetScale(summon.scale, summon.scale, summon.scale);
    summon.model->ambient_offset[3] = 128.0f * std::clamp(summon.alpha, 0.0f, 1.0f);
}

// Swims so from now on, blending from how it swam before.
void SwimAs(const Summon &summon, FishSwim swim) {
    if (summon.model->motion_no != swim) {
        summon.model->SetMotion(swim, kLoop);
    }
}

void Call(Summon &summon) {
    std::vector<int> kinds = CaughtKinds();
    if (kinds.empty()) {
        std::fprintf(stderr, "mardan eins: no fish caught to summon\n");
        return;
    }
    int             kind = kinds[std::clamp(kind_roll(static_cast<int>(kinds.size())), 0, static_cast<int>(kinds.size()) - 1)];
    const FishInfo *info = GetFishInfo(kind);
    std::string     pack = FishSwimFile(GetFishFileName(kind));
    CCharacter     *model = FreeModel(pack.c_str());
    if (info == nullptr || model == nullptr || model->frame == nullptr) {
        std::fprintf(stderr, "mardan eins: %s could not be loaded\n", pack.c_str());
        return;
    }
    float yaw = PlayerYaw();
    int   target = LockedTarget();
    float aim[4] = {};
    if (target >= 0 && NowMonstorUnit != nullptr) {
        NowMonstorUnit->chara[target][0].GetPosition(aim);
    }
    float spot[3];
    SummonSpot(CharaMain.pos, yaw, target >= 0 && NowMonstorUnit != nullptr ? aim : nullptr, spot);
    spot[1] = Ground(spot[0], spot[2], CharaMain.pos[1], CharaMain.pos[1]);

    summon = Summon{};
    summon.model = model;
    summon.kind = kind;
    summon.size = BestCatchSize(SaveData->GetFishingRanks(), kind);
    summon.scale = summon.size / info->model_size; // as the caught fish is shown (CFish::SetScale)
    summon.glow = FishGlow(kind);
    summon.ground = spot[1];
    summon.at[0] = spot[0];
    summon.at[1] = spot[1] - summon.size;
    summon.at[2] = spot[2];
    summon.heading[0] = std::sin(yaw);
    summon.heading[1] = 0.0f;
    summon.heading[2] = std::cos(yaw);
    summon.age = -1; // its first step, this frame, is its frame 0
    summon.phase = FishSummonPhase::kRising;
    model->SetMotion(kSwimHover, kFromStart);
    Pose(summon);
    RipplesStart(spot, std::max(1.0f, summon.size / kRipplesFish));
    ChargeCompleteFlash();
    LogEvent("fish_summon", std::format("\"kind\":{},\"size\":{:.1f},\"times\":{:.3f}", kind, summon.size, FishSummonMultiplier(kind, summon.size)));
}

void Charge() {
    caller.guard.Step(guard_button());
    Summon *free = Free();
    if (free != nullptr && caller.guard.Reached(kSummonGuardFrames)) {
        caller.guard.Latch();
        Call(*free);
    }
}

void Go(Summon &summon) {
    summon.phase = FishSummonPhase::kGoing;
    summon.going = 0;
}

// The fish strikes monster: the weapon's hit at its attack times the fish's multiplier, on the body's largest sphere.
void Strike(const Summon &summon, int monster) {
    if (NowColData == nullptr || NowWeaponHave == nullptr || NowMonstorUnit == nullptr) {
        return;
    }
    float centre[4];
    float radius = std::max(kLeastHitRadius, MonsterBodyCentre(*NowMonstorUnit, monster, centre));
    float times = FishSummonMultiplier(summon.kind, summon.size);
    int   damage = std::max(1, static_cast<int>(std::nearbyint(static_cast<double>(NowWeaponHave->attack * times))));
    int   element = SelectedElement();
    PlantWeaponHit(centre, damage, 1, radius, element >= 0 ? 1 << element : 0);
    LogEvent("fish_summon_strike", std::format("\"monster\":{},\"damage\":{}", monster, damage));
}

void Rise(Summon &summon) {
    float t = std::clamp(static_cast<float>(summon.age - kFishRiseStart) / kFishRiseFrames, 0.0f, 1.0f);
    float eased = 1.0f - (1.0f - t) * (1.0f - t);
    float from = summon.ground - summon.size, to = summon.ground + FishHover(summon.kind, summon.size);
    summon.at[1] = from + (to - from) * eased;
    if (t >= 1.0f) {
        summon.phase = FishSummonPhase::kSwimming;
    }
}

// How far a fish's body reaches below its mouth.
float Below(int kind, float size) {
    const FishInfo *info = GetFishInfo(kind);
    return info != nullptr ? kBodies[kind].below * size / info->model_size : 0.0f;
}

// Where the fish heads: the body of the living monster nearest it within reach, else round the caller.
int Aim(const Summon &summon, float *aim) {
    int monster = NowMonstorUnit != nullptr ? NearestMonster(*NowMonstorUnit, summon.at, kFishSeekReach) : -1;
    if (monster >= 0) {
        MonsterBodyCentre(*NowMonstorUnit, monster, aim);
        return monster;
    }
    float around = std::atan2(summon.at[0] - CharaMain.pos[0], summon.at[2] - CharaMain.pos[2]) + kCircleLead * kDegree;
    aim[0] = CharaMain.pos[0] + std::sin(around) * kFishCircleRadius;
    aim[1] = CharaMain.pos[1] + FishHover(summon.kind, summon.size);
    aim[2] = CharaMain.pos[2] + std::cos(around) * kFishCircleRadius;
    return -1;
}

void Swim(Summon &summon) {
    float       aim[4];
    const int   after = Aim(summon, aim);
    const float body = aim[1];
    SwimAs(summon, FishDrifts(summon.kind) ? kSwimHover : after >= 0 ? kSwimChase
                                                                     : kSwimCruise);
    aim[1] = std::max(aim[1], summon.ground + FishLeastHeight(summon.kind, summon.size));
    const float pace = FishSwimPace(summon.kind);
    if (TurnToward(summon.heading, summon.at, aim, kFishTurnDegrees * pace)) {
        float length = std::sqrt(summon.heading[0] * summon.heading[0] + summon.heading[1] * summon.heading[1] + summon.heading[2] * summon.heading[2]);
        for (float &axis : summon.heading) {
            axis /= length;
        }
    }
    for (int i = 0; i < 3; i++) {
        summon.at[i] += summon.heading[i] * kFishSwimSpeed * pace;
    }
    summon.ground = Ground(summon.at[0], summon.at[2], summon.at[1], summon.ground);
    // Up over a rise in the floor at its own pace, but never under it.
    const float least = summon.ground + FishLeastHeight(summon.kind, summon.size);
    if (summon.at[1] < least) {
        summon.at[1] = std::max(std::min(least, summon.at[1] + kLiftSpeed), summon.ground);
    }
    // It reaches out from its mouth or, over a monster lower than that, from as far down its body.
    float touch[3];
    std::copy(summon.at, summon.at + 3, touch);
    if (after >= 0) {
        touch[1] = std::clamp(body, touch[1] - Below(summon.kind, summon.size), touch[1]);
    }
    int monster = NowMonstorUnit != nullptr ? MonsterTouching(*NowMonstorUnit, touch, kFishReach * summon.size) : -1;
    if (monster >= 0 && MonsterLiving(NowMonstorUnit->monster[monster])) {
        Strike(summon, monster);
        Go(summon);
    } else if (summon.age >= kFishLifeFrames) {
        Go(summon);
    }
}

void Fade(Summon &summon) {
    summon.going++;
    summon.alpha = std::max(0.0f, 1.0f - static_cast<float>(summon.going) / kFishFadeFrames);
    summon.disc = std::max(0.0f, 1.0f - static_cast<float>(summon.going) / kDiscShrinkFrames);
    if (summon.going >= kDiscShrinkFrames) {
        summon = Summon{};
    }
}

void Drive(Summon &summon) {
    summon.age++;
    switch (summon.phase) {
        case FishSummonPhase::kRising:
            Rise(summon);
            break;
        case FishSummonPhase::kSwimming:
            Swim(summon);
            break;
        case FishSummonPhase::kGoing:
            Fade(summon);
            break;
        case FishSummonPhase::kIdle:
            return;
    }
    if (Up(summon)) {
        Pose(summon);
        summon.model->Step();
        if (summon.kind == fish::kIka) {
            IkaLightsStep(*summon.model);
        }
    }
}

// The sword in play that calls fish: in Toan's hand, or by its SynthSphere on Xiao's Super Steve; else -1.
int SwordInHand() {
    if (NowMonstorUnit == nullptr || !(Playing(CHARA_TOAN) || Playing(CHARA_XIAO))) {
        return -1;
    }
    auto sword = std::ranges::find_if(kSwords, [](const FishSword &one) { return WeaponActive(one.item); });
    return sword != std::end(kSwords) ? sword->item : -1;
}

// How near the ways from a to b and from c to d come to each other.
float WaysApart(const float *a, const float *b, const float *c, const float *d) {
    float ab[3], cd[3], ca[3];
    float along_ab = 0.0f, along_cd = 0.0f, both = 0.0f, ab_ca = 0.0f, cd_ca = 0.0f;
    for (int i = 0; i < 3; i++) {
        ab[i] = b[i] - a[i];
        cd[i] = d[i] - c[i];
        ca[i] = a[i] - c[i];
        along_ab += ab[i] * ab[i];
        along_cd += cd[i] * cd[i];
        both += ab[i] * cd[i];
        ab_ca += ab[i] * ca[i];
        cd_ca += cd[i] * ca[i];
    }
    const float skew = along_ab * along_cd - both * both; // 0 when they run the same way, or either is a point
    float       s = skew > 1e-6f ? std::clamp((both * cd_ca - ab_ca * along_cd) / skew, 0.0f, 1.0f) : 0.0f;
    const float t = along_cd > 0.0f ? std::clamp((both * s + cd_ca) / along_cd, 0.0f, 1.0f) : 0.0f;
    s = along_ab > 0.0f ? std::clamp((both * t - ab_ca) / along_ab, 0.0f, 1.0f) : 0.0f;
    float apart = 0.0f;
    for (int i = 0; i < 3; i++) {
        const float gap = ca[i] + ab[i] * s - cd[i] * t;
        apart += gap * gap;
    }
    return std::sqrt(apart);
}

// Whether a shot of radius going from from to to in this step meets the fish's body: its middle line from nose to tail,
// as thick as the body.
bool Meets(const Summon &summon, const float *from, const float *to, float radius) {
    const FishInfo *info = GetFishInfo(summon.kind);
    if (info == nullptr) {
        return false;
    }
    const float half = kBodies[summon.kind].half * summon.size / info->model_size;
    const float reach = std::max(0.0f, summon.size / 2.0f - half);
    float       middle[3], nose[3], tail[3];
    FishBodyMiddle(summon.kind, summon.size, summon.at, summon.heading, middle);
    for (int i = 0; i < 3; i++) {
        nose[i] = middle[i] + summon.heading[i] * reach;
        tail[i] = middle[i] - summon.heading[i] * reach;
    }
    return WaysApart(from, to, nose, tail) <= half + radius;
}

// Whether the fish is out of the ground to be seen.
bool Shown(const Summon &summon) {
    return Up(summon) && summon.model != nullptr && summon.age >= kFishRiseStart && summon.alpha > 0.0f;
}

} // namespace

float FishSummonMultiplier(int fish_kind, float size) {
    const FishInfo *info = GetFishInfo(fish_kind);
    if (info == nullptr || size <= 0.0f) {
        return 0.0f;
    }
    const bool rare = fish_kind == fish::kUmadakara || fish_kind == fish::kSkeletonGarayan || std::ranges::contains(fish::kGarayans, fish_kind);
    return static_cast<float>(FishPoints(*info, size)) / (rare ? kRareFishPointsPerTime : kFishPointsPerTime);
}

float FishSwimPace(int fish_kind) {
    switch (fish_kind) {
        case fish::kKaiji:
        case fish::kTuna:
            return 2.0f;
        case fish::kHamahama:
        case fish::kHeela:
        case fish::kUmadakara:
        case fish::kOpah:
            return 1.5f;
        case fish::kBon:
        case fish::kPiccoly:
        case fish::kTarton:
        case fish::kPupfish:
            return 0.5f;
        case fish::kMoonRay:
            return 0.75f;
        case fish::kManbo:
            return 0.1f;
        default:
            return 1.0f;
    }
}

bool FishDrifts(int fish_kind) {
    return fish_kind == fish::kManbo;
}

void FishRotation(const float *heading, float roll, float *rotation) {
    const float yaw = std::atan2(heading[0], heading[2]), pitch = -std::asin(std::clamp(heading[1], -1.0f, 1.0f));
    const float sy = std::sin(yaw), cy = std::cos(yaw), sp = std::sin(pitch), cp = std::cos(pitch), sr = std::sin(roll), cr = std::cos(roll);
    // Rolled first, then pitched and turned: where that takes x, and y and z's heights over it, read back as turns in
    // the order the frame makes them.
    const float x[3] = {cy * cr + sy * sp * sr, cp * sr, -sy * cr + cy * sp * sr};
    const float y2 = sy * sr + cy * sp * cr, z2 = cy * cp;
    rotation[0] = std::atan2(y2, z2);
    rotation[1] = -std::asin(std::clamp(x[2], -1.0f, 1.0f));
    rotation[2] = std::atan2(x[1], x[0]);
}

float BestCatchSize(std::span<const SV_FISH_DATA> records, int fish_kind) {
    float best = 0.0f;
    for (const SV_FISH_DATA &record : records) {
        if (record.fish_id == fish_kind && record.rank > best) {
            best = record.rank;
        }
    }
    return best / 10.0f;
}

void SummonSpot(const float *player, float yaw, const float *target, float *spot) {
    spot[0] = player[0] + std::sin(yaw) * kSummonAhead;
    spot[1] = player[1];
    spot[2] = player[2] + std::cos(yaw) * kSummonAhead;
    if (target == nullptr) {
        return;
    }
    float dx = (target[0] - player[0]) / 2.0f, dz = (target[2] - player[2]) / 2.0f;
    if (dx * dx + dz * dz < kSummonAhead * kSummonAhead) {
        spot[0] = player[0] + dx;
        spot[2] = player[2] + dz;
    }
}

void FishBodyMiddle(int fish_kind, float size, const float *at, const float *heading, float *middle) {
    std::copy(at, at + 3, middle);
    const FishInfo *info = GetFishInfo(fish_kind);
    if (info == nullptr) {
        return;
    }
    const float up = kBodies[fish_kind].middle * size / info->model_size;
    const float level = std::hypot(heading[0], heading[2]);
    if (level > 0.0f) {
        middle[0] -= heading[0] * heading[1] / level * up;
        middle[2] -= heading[2] * heading[1] / level * up;
    }
    middle[1] += level * up;
}

float FishLeastHeight(int fish_kind, float size) {
    return Below(fish_kind, size) + kFishClearance;
}

float FishHover(int fish_kind, float size) {
    return std::max(kFishHover, FishLeastHeight(fish_kind, size));
}

std::array<std::uint8_t, 3> FishGlow(int fish_kind) {
    return fish_kind >= 0 && fish_kind < fish::kKindCount ? kGlows[fish_kind] : std::array<std::uint8_t, 3>{};
}

int FishSummonLimit(int item_no) {
    auto sword = std::ranges::find(kSwords, item_no, &FishSword::item);
    return sword != std::end(kSwords) ? sword->fish : 0;
}

int FishSummonCount() {
    return static_cast<int>(std::ranges::count_if(summons, Up));
}

FishSummonPhase FishSummonState(int place) {
    return summons[place].phase;
}

int SummonedFishKind(int place) {
    return Up(summons[place]) ? summons[place].kind : -1;
}

int SummonedFishSwim(int place) {
    return Up(summons[place]) && summons[place].model != nullptr ? summons[place].model->motion_no : -1;
}

float SummonedFishSize(int place) {
    return Up(summons[place]) ? summons[place].size : 0.0f;
}

void SummonedFishAt(float *at, int place) {
    std::copy(summons[place].at, summons[place].at + 3, at);
}

void SummonedFishHeading(float *heading, int place) {
    std::copy(summons[place].heading, summons[place].heading + 3, heading);
}

void FishSummonStep() {
    const int sword = SwordInHand();
    if (caller.chara >= 0 && (sword != caller.sword || UserStatus->cur_chara != caller.chara)) {
        FishSummonReset(); // the sword put away: its fish go with it
    }
    if (sword < 0) {
        return;
    }
    caller.chara = UserStatus->cur_chara;
    caller.sword = sword;
    Charge();
    RipplesStep();
    for (Summon &summon : summons) {
        if (Up(summon)) {
            Drive(summon);
        }
    }
}

void FishSummonDraw() {
    if (BtEventMode != 0) {
        return;
    }
    // The glows first, over the floor they dip into, then the fish over them.
    for (const Summon &summon : summons) {
        if (Shown(summon)) {
            float middle[3];
            FishBodyMiddle(summon.kind, summon.size, summon.at, summon.heading, middle);
            DrawGlowDiscBehind(summon.glow, middle, summon.size * summon.disc, kDiscBehind * summon.size, kDiscPull * summon.size);
        }
    }
    for (const Summon &summon : summons) {
        if (Shown(summon)) {
            DrawFloorCharacter(*summon.model);
        }
    }
}

void FishSummonLight(const CCharacter &character, float *ambient) {
    if (caller.chara < 0) {
        return;
    }
    if (&character == &CharaMain) {
        if (Free() != nullptr && !caller.guard.Latched() && caller.guard.Held() >= 0) {
            float ramp = std::clamp(1.0f - static_cast<float>(kSummonGuardFrames - caller.guard.Held()) / kSummonRampFrames, 0.0f, 1.0f);
            for (int c = 0; c < 3; c++) {
                ambient[c] += kChargeColour[c] * kRampPeak * ramp;
            }
        }
    } else if (std::ranges::any_of(summons, [&](const Summon &summon) { return Up(summon) && summon.model == &character; })) {
        for (int c = 0; c < 3; c++) {
            ambient[c] += kFishTint * character.fade[0];
        }
    }
}

SHOT_COLLISION_RESULT FishSummonShot(const CSHOT_EFFECT &effect, int slot, SHOT_COLLISION_RESULT result, float *hit_position,
                                     const float *position) {
    constexpr int kFlying = 1; // CSHOT_EFFECT's phase
    if (result != SHOT_COLLISION_NONE || effect.effect_data == nullptr || effect.effect_data->target == kHitsMonsters ||
        effect.phase[slot] != kFlying) {
        return result;
    }
    const float *velocity = effect.velocity[slot];
    if (velocity[0] == 0.0f && velocity[1] == 0.0f && velocity[2] == 0.0f) {
        return result; // it stands where it is: no projectile
    }
    const float next[3] = {position[0] + velocity[0], position[1] + velocity[1], position[2] + velocity[2]};
    for (Summon &summon : summons) {
        if (Shown(summon) && summon.phase != FishSummonPhase::kGoing && Meets(summon, position, next, effect.effect_data->radius[kFlying])) {
            Go(summon);
            LogEvent("fish_summon_shot", std::format("\"kind\":{}", summon.kind));
            // A wall: stopped where it is.
            std::copy(position, position + 3, hit_position);
            return SHOT_COLLISION_MAP;
        }
    }
    return result;
}

void FishSummonReset() {
    RipplesEnd();
    std::ranges::fill(summons, Summon{});
    caller = Caller{};
}

void SetFishSummonGuardButton(SummonButtonHeld held) {
    guard_button = held != nullptr ? held : ControllerGuard;
}

void SetFishSummonKindRoll(SummonKindRoll roll) {
    kind_roll = roll != nullptr ? roll : ModRoll;
}

} // namespace expanded
