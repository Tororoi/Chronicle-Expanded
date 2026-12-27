#include "expanded/town/manbo.hpp"

#include <format>
#include <optional>
#include <string>

#include "editloop3.hpp"
#include "expanded/core/menu_text.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/manbo_model.hpp"
#include "expanded/debug/event_log.hpp"
#include "localize/localize.hpp"

namespace expanded {

namespace {

constexpr int kEastHarborSpot = 3; // FishingLoadFish's

constexpr FishInfo kManboInfo = {
    16.05f, 10.0f, 30.0f, 50, 100, {0.2f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}
};

// kManboFile, as the game asks for its files' names.
std::string manbo_file = kManboFile;

std::optional<std::string> ManboName() {
    return LocalizeText("expanded.fish.manbo", "Manbo");
}

[[maybe_unused]] const bool kNamed = (SetInsertedName(kManboNameMessage, ManboName), true);

} // namespace

const FishInfo &ManboInfo() {
    return kManboInfo;
}

int ManboFishKind(int spot, int kind, int time) {
    if (spot != kEastHarborSpot || time != ED_TIME_DAY || ModRoll(kManboOneIn) != 0) {
        return kind;
    }
    LogEvent("manbo", std::format("\"kind\":{}", kind));
    return fish::kManbo;
}

const FishInfo *AddedFishInfo(int kind) {
    return kind == fish::kManbo ? &kManboInfo : nullptr;
}

char *AddedFishFile(int kind) {
    return kind == fish::kManbo ? manbo_file.data() : nullptr;
}

int AddedFishMessage(int kind) {
    return kind == fish::kManbo ? kManboNameMessage : 0;
}

} // namespace expanded
