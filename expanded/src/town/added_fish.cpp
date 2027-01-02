#include "expanded/town/added_fish.hpp"

#include <algorithm>
#include <cstddef>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "editloop3.hpp"
#include "expanded/core/menu_text.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/added_fish_models.hpp"
#include "expanded/debug/event_log.hpp"
#include "expanded/town/fishing.hpp"
#include "localize/localize.hpp"

namespace expanded {

namespace {

// FishInfo: the length of its model, its smallest and largest size (tens of cm), the points for each, and the baits it
// likes in esa_info's order.
constexpr AddedFish kAddedFishes[] = {
    // A Baron Garayan's sizes; the Gooey Peach, and a little the Evy.
    {fish::kManbo,
     kEastHarbor,
     ED_TIME_DAY,
     20,
     kManboNameMessage,
     "expanded.fish.manbo",
     "Manbo",
     kManboFile,
     {16.05f, 10.0f, 30.0f, 50, 100, {0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}},
    // The Throbbing Cherry; Cheese half as well.
    {fish::kOpah,
     kYellowDropsSpot,
     ED_TIME_NIGHT,
     10,
     kOpahNameMessage,
     "expanded.fish.opah",
     "Opah",
     kOpahFile,
     {17.7f, 10.0f, 20.0f, 40, 80, {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}  },
    // One in seven, as each of the harbor's everyday fish (the Tuna's one in six of the rest is a seventh too); the Evy, half as well the Petite Fish, a little the Bomb Nuts.
    {fish::kFlapFlap,
     kEastHarbor,
     kAnyTime,
     7,
     kFlapFlapNameMessage,
     "expanded.fish.flap_flap",
     "Flap Flap",
     kFlapFlapFile,
     {20.95f, 8.0f, 14.0f, 20, 50, {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f}}  },
    // The Mimi and the Prickly; half as well every other bait but the Poisonous Apple and the Fruit of Eden.
    {fish::kPupfish,
     kMuskaLackaOasis,
     kAnyTime,
     10,
     kPupfishNameMessage,
     "expanded.fish.pupfish",
     "Pupfish",
     kPupfishFile,
     {17.15f, 2.0f, 5.0f, 50, 150, {0.5f, 1.0f, 1.0f, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}}  },
    // The Petite Fish; half as well the Evy, the Gooey Peach, the Bomb Nuts and Cheese.
    {fish::kIka,
     kYellowDropsSpot,
     kAnyTime,
     kInSpotsList,
     kIkaNameMessage,
     "expanded.fish.ika",
     "Ika",
     kIkaFile,
     {19.32f, 8.0f, 14.0f, 30, 60, {0.5f, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}}  },
    // After the Flap Flap's one in seven, one in six of what is left: a seventh. The Petite Fish and the Throbbing Cherry; a little the Evy.
    {fish::kTuna,
     kEastHarbor,
     kAnyTime,
     6,
     kTunaNameMessage,
     "expanded.fish.tuna",
     "Tuna",
     kTunaFile,
     {18.0f, 12.0f, 25.0f, 50, 100, {0.2f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}} }, // Cheese; half as well the Evy and the Prickly, a little the Petite Fish.
    {fish::kMoonRay,
     kYellowDropsSpot,
     kAnyTime,
     kInSpotsList,
     kMoonRayNameMessage,
     "expanded.fish.moon_ray",
     "Moon Ray",
     kMoonRayFile,
     {18.35f, 8.0f, 16.0f, 40, 80, {0.5f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f}}  },
    // The Mardan Garayan's sizes, and its one bait, the Poisonous Apple; half its points.
    {fish::kSkeletonGarayan,
     kDarkShrineSpot,
     kAnyTime,
     kInSpotsList,
     kSkeletonGarayanNameMessage,
     "expanded.fish.skeleton_garayan",
     "Skeleton Garayan",
     kSkeletonGarayanFile,
     {21.0f, 10.0f, 16.0f, 100, 200, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}}},
};

const AddedFish *Added(int kind) {
    auto fish = std::ranges::find(kAddedFishes, kind, &AddedFish::kind);
    return fish == std::end(kAddedFishes) ? nullptr : &*fish;
}

template <std::size_t I>
std::optional<std::string> Name() {
    return LocalizeText(kAddedFishes[I].name_key, kAddedFishes[I].name);
}

template <std::size_t... I>
bool SetNames(std::index_sequence<I...>) {
    (SetInsertedName(kAddedFishes[I].name_message, Name<I>), ...);
    return true;
}

[[maybe_unused]] const bool kNamed = SetNames(std::make_index_sequence<std::size(kAddedFishes)>());

} // namespace

std::span<const AddedFish> AddedFishes() {
    return kAddedFishes;
}

int AddedFishKind(int spot, int kind, int time) {
    if (std::ranges::contains(fish::kGarayans, kind)) {
        return kind;
    }
    for (const AddedFish &fish : kAddedFishes) {
        if (fish.one_in != kInSpotsList && spot == fish.spot && (fish.time == kAnyTime || time == fish.time) && ModRoll(fish.one_in) == 0) {
            LogEvent("added_fish", std::format("\"kind\":{},\"instead_of\":{}", fish.kind, kind));
            return fish.kind;
        }
    }
    return kind;
}

const FishInfo *AddedFishInfo(int kind) {
    const AddedFish *fish = Added(kind);
    return fish != nullptr ? &fish->info : nullptr;
}

char *AddedFishFile(int kind) {
    // As the game asks for its files' names.
    static std::vector<std::string> files = [] {
        std::vector<std::string> names;
        for (const AddedFish &fish : kAddedFishes) {
            names.emplace_back(fish.file);
        }
        return names;
    }();
    const AddedFish *fish = Added(kind);
    return fish != nullptr ? files[static_cast<std::size_t>(fish - kAddedFishes)].data() : nullptr;
}

int AddedFishMessage(int kind) {
    const AddedFish *fish = Added(kind);
    return fish != nullptr ? fish->name_message : 0;
}

} // namespace expanded
