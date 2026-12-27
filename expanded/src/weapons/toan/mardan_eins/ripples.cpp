#include "expanded/weapons/toan/mardan_eins/ripples.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "bt_shot_effect.hpp"
#include "expanded/dungeon/collision_hits.hpp"
#include "expanded/dungeon/floor_height.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "frame.hpp"
#include "framevu1.hpp"
#include "shot_effect.hpp"

namespace expanded::mardan_eins {

namespace {

// kame_ex1.chr: its one clip playing once where it is put, no flight and no hit.
// clang-format off
BT_SHOT_EFFECT ripples = {"kame_ex1", 0, 0, {}, {}, -1, 0, 0, 3, kHitsMonsters, {0, -1, -1, -1}, 0, {0, 0}, 1.0f, 0, {-1, -1, -1, -1}};
// clang-format on

// The bubbles' clusters: each one's frame, under its group's (awa*) and kClusterZ along z from it, and where its bubbles
// are across the ground (x, z) at rest.
struct Cluster {
    const char *frame;
    float       x, z;
};

constexpr float   kClusterZ = 64.0f;
constexpr Cluster kClusters[] = {
    {"null2_1",     -38.5f, 41.8f },
    {"null2_1_1",   49.2f,  25.1f },
    {"null2_1_2",   -59.7f, 20.1f },
    {"null2_1_3",   21.1f,  51.1f },
    {"null2_1_7",   26.5f,  28.8f },
    {"null2_1_1_1", -21.8f, 40.1f },
    {"null2_1_2_1", 23.3f,  -45.9f},
    {"null2_1_3_1", -48.7f, -33.9f},
};
constexpr float kClustersMiddle[2] = {-6.1f, 15.9f}; // of the eight

struct Burst {
    CSHOT_EFFECT *effect = nullptr;
    int           slot = -1;
    float         spot[3] = {};
};

Burst bursts[kRipplesShots];

void OnFloor() {
    std::ranges::fill(bursts, Burst{});
}

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(OnFloor), true);

bool Live(const Burst &burst) {
    return burst.effect != nullptr && burst.slot >= 0 && burst.effect->effect_data == &ripples && burst.effect->active[burst.slot] != 0;
}

// Two bubbles of their own that come up after the clusters are gone, as the fish swims off: not drawn.
constexpr const char *kLateBubbles[] = {"grid1__cappzba13", "grid1__cappzba_2"};

void Place(CFrame &frame, float x, float y, float z) {
    frame.srt = false;
    frame.local[3][0] = x;
    frame.local[3][1] = y;
    frame.local[3][2] = z;
    frame.world_valid = false;
}

// Every bubble group under frame moved up out of the water, and its cluster in over the ripples' middle. Neither carries
// a motion of its own (only the bubbles do), so their place stays as it is set.
void GatherBubbles(CFrame *frame) {
    for (; frame != nullptr; frame = frame->brother) {
        if (std::strncmp(frame->name, "awa", 3) == 0) {
            Place(*frame, 0.0f, kBubbleLift, 0.0f);
        }
        for (const Cluster &cluster : kClusters) {
            if (std::strcmp(frame->name, cluster.frame) == 0) {
                Place(*frame, (cluster.x - kClustersMiddle[0]) * kBubbleSpread - cluster.x, 0.0f,
                      kClusterZ + (cluster.z - kClustersMiddle[1]) * kBubbleSpread - cluster.z);
            }
        }
        for (const char *late : kLateBubbles) {
            if (std::strcmp(frame->name, late) == 0) {
                static_cast<CFrameVu1 *>(frame)->attr.draw_on |= 4;
            }
        }
        GatherBubbles(frame->child);
    }
}

// The height the ripples lie at over spot: just over the highest floor under them.
float Level(const float *spot, float reach) {
    constexpr int   kWays = 12;
    constexpr float kTurn = 6.2831853f;
    float           level = spot[1];
    for (float out : {0.5f, 1.0f}) {
        for (int way = 0; way < kWays; way++) {
            const float angle = kTurn * static_cast<float>(way) / kWays;
            float       floor = 0.0f;
            if (FloorUnder(spot[0] + std::sin(angle) * out * reach, spot[2] + std::cos(angle) * out * reach,
                           spot[1] + kRipplesStep, &floor)) {
                level = std::max(level, floor);
            }
        }
    }
    return level + kRipplesLift;
}

void PutOut(Burst &burst) {
    if (Live(burst)) {
        burst.effect->active[burst.slot] = 0;
    }
    burst = Burst{};
}

} // namespace

BT_SHOT_EFFECT *RipplesEffect() {
    return &ripples;
}

bool RipplesStart(const float *spot, float times) {
    int index = ShotEffectIndex(&ripples);
    if (index < 0) {
        std::fprintf(stderr, "mardan eins: the ripples are not loaded on this floor\n");
        return false;
    }
    auto   free = std::ranges::find_if(bursts, [](const Burst &one) { return !Live(one); });
    Burst &burst = free != std::end(bursts) ? *free : bursts[0];
    PutOut(burst);
    CSHOT_EFFECT *effect = ShotEffectAt(index);
    const float   at[3] = {spot[0], Level(spot, kRipplesReach * times), spot[2]};
    int           slot = SpawnStill(*effect, at);
    if (slot < 0) {
        return false;
    }
    burst.effect = effect;
    burst.slot = slot;
    std::copy(at, at + 3, burst.spot);
    CCharacter &model = effect->chara[slot];
    const float scale = kRipplesScale * times;
    model.SetScale(scale, scale, scale);
    model.SetRotation(0.0f, 0.0f, 0.0f);
    model.motion_speed = kRipplesRate;
    if (model.frame != nullptr) {
        GatherBubbles(model.frame->child);
    }
    return true;
}

void RipplesStep() {
    for (Burst &burst : bursts) {
        if (!Live(burst)) {
            burst = Burst{};
            continue;
        }
        CCharacter &model = burst.effect->chara[burst.slot];
        model.SetPosition(burst.spot[0], burst.spot[1], burst.spot[2]);
        model.motion_speed = kRipplesRate;
    }
}

void RipplesEnd() {
    std::ranges::for_each(bursts, PutOut);
}

bool RipplesPlaying() {
    return std::ranges::any_of(bursts, Live);
}

} // namespace expanded::mardan_eins
