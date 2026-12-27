#include "expanded/weapons/toan/mardan_eins.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <format>
#include <string>
#include <vector>

#include "character.hpp"
#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/debug/event_log.hpp"
#include "expanded/dungeon/floor_characters.hpp"
#include "expanded/dungeon/floor_height.hpp"
#include "expanded/dungeon/glow_sprite.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/enemies/monster_queries.hpp"
#include "expanded/town/fish_kinds.hpp"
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
};

// Each kind's body from its mouth over its swims (8 is no fish), in its model's units: how far above it the middle of its
// side silhouette is, and how far below it the body reaches at its lowest.
struct FishBody {
    float middle, below;
};

constexpr FishBody kBodies[fish::kKindCount] = {
    {2.02f,  3.0f}, // Bobo
    {-0.92f, 5.3f}, // Gobbler
    {2.62f,  3.9f}, // Nonky
    {2.04f,  7.2f}, // Kaiji
    {-1.02f, 8.0f}, // Baku Baku
    {0.92f,  6.6f}, // Mardan Garayan
    {-0.48f, 5.0f}, // Gummy
    {1.49f,  5.7f}, // Niler
    {0.00f,  0.0f},
    {1.61f,  2.6f}, // Umadakara
    {1.50f,  5.8f}, // Tarton
    {2.28f,  5.9f}, // Piccoly
    {0.52f,  5.1f}, // Bon
    {0.83f,  2.8f}, // Hamahama
    {-0.45f, 9.4f}, // Negie
    {0.76f,  4.3f}, // Den
    {-0.37f, 6.4f}, // Heela
    {0.96f,  8.1f}, // Baron Garayan
};

struct Summon {
    int                         chara = -1; // whose it is (-1: no wielder)
    GuardHold                   guard;      // latched once it calls one, until R1 is let go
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

Summon summon;

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(FishSummonReset), true);

[[maybe_unused]] const bool kRegistered =
    (RegisterWeaponShotEffect(ITEM_WEAPON_MARDAN_EINS, WeaponShotForm::Weapon, RipplesEffect(), kRipplesShots, kRipplesFile), true);

bool ControllerGuard() {
    return GamePad.On(PAD_R1) != 0;
}

SummonButtonHeld guard_button = ControllerGuard;

SummonKindRoll kind_roll = ModRoll;

bool Up() {
    return summon.phase != FishSummonPhase::kIdle;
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

void TakeDown() {
    RipplesEnd();
    summon.phase = FishSummonPhase::kIdle;
    summon.model = nullptr;
    summon.kind = -1;
}

void Pose() {
    if (summon.model == nullptr) {
        return;
    }
    float yaw = std::atan2(summon.heading[0], summon.heading[2]);
    float pitch = -std::asin(std::clamp(summon.heading[1], -1.0f, 1.0f));
    // The model lies along its own +z, its mouth at its root and its tail model_size behind: the root goes half the
    // fish's length ahead of its middle.
    float ahead = summon.size / 2.0f;
    summon.model->SetPosition(summon.at[0] + summon.heading[0] * ahead, summon.at[1] + summon.heading[1] * ahead,
                              summon.at[2] + summon.heading[2] * ahead);
    summon.model->SetRotation(pitch, yaw, 0.0f);
    summon.model->SetScale(summon.scale, summon.scale, summon.scale);
    summon.model->ambient_offset[3] = 128.0f * std::clamp(summon.alpha, 0.0f, 1.0f);
}

// Swims so from now on, blending from how it swam before.
void SwimAs(FishSwim swim) {
    if (summon.model->motion_no != swim) {
        summon.model->SetMotion(swim, kLoop);
    }
}

void Call() {
    std::vector<int> kinds = CaughtKinds();
    if (kinds.empty()) {
        std::fprintf(stderr, "mardan eins: no fish caught to summon\n");
        return;
    }
    int             kind = kinds[std::clamp(kind_roll(static_cast<int>(kinds.size())), 0, static_cast<int>(kinds.size()) - 1)];
    const FishInfo *info = GetFishInfo(kind);
    std::string     pack = FishSwimFile(GetFishFileName(kind));
    CCharacter     *model = EnterFloorCharacter(pack.c_str(), kFishCfg);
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
    summon.going = 0;
    summon.alpha = 1.0f;
    summon.disc = 1.0f;
    summon.phase = FishSummonPhase::kRising;
    model->SetMotion(kSwimHover, kFromStart);
    Pose();
    RipplesStart(spot, std::max(1.0f, summon.size / kRipplesFish));
    ChargeCompleteFlash();
    LogEvent("fish_summon", std::format("\"kind\":{},\"size\":{:.1f},\"times\":{:.3f}", kind, summon.size, FishSummonMultiplier(kind, summon.size)));
}

void Charge() {
    summon.guard.Step(guard_button());
    if (!Up() && summon.guard.Reached(kSummonGuardFrames)) {
        summon.guard.Latch();
        Call();
    }
}

void Go() {
    summon.phase = FishSummonPhase::kGoing;
    summon.going = 0;
}

// The fish strikes monster: the weapon's hit at its attack times the fish's multiplier, on the body's largest sphere.
void Strike(int monster) {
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

void Rise() {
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

// Where the fish heads: the body of the living monster nearest it within reach, else round Toan.
int Aim(float *aim) {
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

void Swim() {
    float       aim[4];
    const int   after = Aim(aim);
    const float body = aim[1];
    SwimAs(after >= 0 ? kSwimChase : kSwimCruise);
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
        Strike(monster);
        Go();
    } else if (summon.age >= kFishLifeFrames) {
        Go();
    }
}

void Fade() {
    summon.going++;
    summon.alpha = std::max(0.0f, 1.0f - static_cast<float>(summon.going) / kFishFadeFrames);
    summon.disc = std::max(0.0f, 1.0f - static_cast<float>(summon.going) / kDiscShrinkFrames);
    if (summon.going >= kDiscShrinkFrames) {
        TakeDown();
    }
}

void Drive() {
    summon.age++;
    RipplesStep();
    switch (summon.phase) {
        case FishSummonPhase::kRising:
            Rise();
            break;
        case FishSummonPhase::kSwimming:
            Swim();
            break;
        case FishSummonPhase::kGoing:
            Fade();
            break;
        case FishSummonPhase::kIdle:
            return;
    }
    if (Up()) {
        Pose();
        summon.model->Step();
    }
}

bool Active() {
    return NowMonstorUnit != nullptr && Playing(CHARA_TOAN) && WeaponWielded(ITEM_WEAPON_MARDAN_EINS);
}

// Whether the fish is out of the ground to be seen.
bool Shown() {
    return Up() && summon.model != nullptr && summon.age >= kFishRiseStart && summon.alpha > 0.0f;
}

} // namespace

float FishSummonMultiplier(int fish_kind, float size) {
    const FishInfo *info = GetFishInfo(fish_kind);
    if (info == nullptr || size <= 0.0f) {
        return 0.0f;
    }
    const bool rare = fish_kind == fish::kUmadakara || std::ranges::contains(fish::kGarayans, fish_kind);
    return static_cast<float>(FishPoints(*info, size)) / (rare ? kRareFishPointsPerTime : kFishPointsPerTime);
}

float FishSwimPace(int fish_kind) {
    switch (fish_kind) {
        case fish::kKaiji:
            return 2.0f;
        case fish::kHamahama:
        case fish::kHeela:
        case fish::kUmadakara:
            return 1.5f;
        case fish::kBon:
        case fish::kPiccoly:
        case fish::kTarton:
            return 0.5f;
        default:
            return 1.0f;
    }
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

FishSummonPhase FishSummonState() {
    return summon.phase;
}

int SummonedFishKind() {
    return Up() ? summon.kind : -1;
}

int SummonedFishSwim() {
    return Up() && summon.model != nullptr ? summon.model->motion_no : -1;
}

float SummonedFishSize() {
    return Up() ? summon.size : 0.0f;
}

void SummonedFishAt(float *at) {
    std::copy(summon.at, summon.at + 3, at);
}

void SummonedFishHeading(float *heading) {
    std::copy(summon.heading, summon.heading + 3, heading);
}

void FishSummonStep() {
    bool active = Active();
    if (summon.chara >= 0 && (!active || UserStatus->cur_chara != summon.chara)) {
        FishSummonReset(); // the sword put away: the fish goes with it
    }
    if (!active) {
        return;
    }
    summon.chara = UserStatus->cur_chara;
    Charge();
    if (Up()) {
        Drive();
    }
}

void FishSummonDraw() {
    if (!Shown() || BtEventMode != 0) {
        return;
    }
    // The glow first, over the floor it dips into, then the fish over the glow.
    float middle[3];
    FishBodyMiddle(summon.kind, summon.size, summon.at, summon.heading, middle);
    DrawGlowDiscBehind(summon.glow, middle, summon.size * summon.disc, kDiscBehind * summon.size, kDiscPull * summon.size);
    DrawFloorCharacter(*summon.model);
}

void FishSummonLight(const CCharacter &character, float *ambient) {
    if (summon.chara < 0) {
        return;
    }
    if (&character == &CharaMain && !Up() && !summon.guard.Latched() && summon.guard.Held() >= 0) {
        float ramp = std::clamp(1.0f - static_cast<float>(kSummonGuardFrames - summon.guard.Held()) / kSummonRampFrames, 0.0f, 1.0f);
        for (int c = 0; c < 3; c++) {
            ambient[c] += kChargeColour[c] * kRampPeak * ramp;
        }
    } else if (Up() && &character == summon.model) {
        for (int c = 0; c < 3; c++) {
            ambient[c] += kFishTint;
        }
    }
}

void FishSummonReset() {
    TakeDown();
    summon = Summon{};
}

void SetFishSummonGuardButton(SummonButtonHeld held) {
    guard_button = held != nullptr ? held : ControllerGuard;
}

void SetFishSummonKindRoll(SummonKindRoll roll) {
    kind_roll = roll != nullptr ? roll : ModRoll;
}

} // namespace expanded
