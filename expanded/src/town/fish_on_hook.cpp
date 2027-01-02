#include "expanded/town/fish_on_hook.hpp"

#include <algorithm>

#include "expanded/town/fish_kinds.hpp"

namespace expanded {

namespace {

// Where on the hook a mouth sits: at the front of the head, over the bend, whose point then stands by the upper lip; or under
// it, nearer the point, which goes up into the head.
constexpr std::array<float, 2> kAtTheBend = {-0.1f, -1.5f};
constexpr std::array<float, 2> kByThePoint = {-0.3f, -1.5f};

struct Mouth {
    int                  kind;
    float                up, ahead; // from its model's origin, in the model's units
    std::array<float, 2> at;
};

constexpr Mouth kMouths[] = {
    {fish::kNonky,     0.0f,   0.0f,   kAtTheBend },
    {fish::kGummy,     0.0f,   0.0f,   kAtTheBend },
    {fish::kUmadakara, 0.0f,   0.0f,   kAtTheBend },
    {fish::kPiccoly,   0.0f,   0.0f,   kAtTheBend },
    {fish::kHeela,     0.0f,   0.0f,   kAtTheBend },
    {fish::kPupfish,   0.0f,   0.0f,   kAtTheBend },
    {fish::kHamahama,  -0.5f,  -1.5f,  kByThePoint},
    {fish::kFlapFlap,  -0.73f, -1.99f, kByThePoint},
    {fish::kMoonRay,   -0.58f, -2.62f, kByThePoint},
};

} // namespace

std::array<float, 2> FishOnHook(int kind, float scale) {
    const auto mouth = std::ranges::find(kMouths, kind, &Mouth::kind);
    if (mouth == std::end(kMouths)) {
        return {0.0f, 0.0f};
    }
    // The held fish is turned nose up, its back toward -x.
    return {mouth->at[0] + scale * mouth->up, mouth->at[1] - scale * mouth->ahead};
}

} // namespace expanded
