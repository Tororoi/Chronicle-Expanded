#include <gtest/gtest.h>

#include "expanded/town/fish_kinds.hpp"
#include "expanded/town/fish_on_hook.hpp"

namespace {

using expanded::FishOnHook;
namespace fish = expanded::fish;

TEST(FishOnHook, AFishWhoseHeadHoldsTheHookStaysAtItsEye) {
    for (int kind : {fish::kBobo, fish::kBaronGarayan, fish::kManbo, fish::kOpah, fish::kIka, fish::kTuna}) {
        EXPECT_EQ(FishOnHook(kind, 0.5f), (std::array{0.0f, 0.0f})) << kind;
    }
}

TEST(FishOnHook, AMouthAtTheFrontHangsFromTheBendAtAnySize) {
    EXPECT_EQ(FishOnHook(fish::kGummy, 0.3f), FishOnHook(fish::kGummy, 0.6f));
    EXPECT_FLOAT_EQ(FishOnHook(fish::kPupfish, 0.2f)[1], -1.5f);
}

TEST(FishOnHook, TheMoonRaysMouthStaysOnTheHookAsTheRayGrows) {
    for (float scale : {0.44f, 0.87f}) {
        const auto at = FishOnHook(fish::kMoonRay, scale);
        EXPECT_FLOAT_EQ(at[0] + scale * 0.58f, -0.3f); // its mouth is 0.58 below its snout's tip
        EXPECT_FLOAT_EQ(at[1] - scale * 2.62f, -1.5f); // and 2.62 behind it
    }
}

} // namespace
