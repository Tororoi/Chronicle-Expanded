#include "expanded/data/data.hpp"

#include <chrono>
#include <format>
#include <stdexcept>
#include <vector>

#include "expanded/data/added_fish_models.hpp"
#include "expanded/data/boss_model.hpp"
#include "expanded/data/colossus_pop.hpp"
#include "expanded/data/dark_shrine.hpp"
#include "expanded/data/data_build.hpp"
#include "expanded/data/data_version.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/data/fishing_poses.hpp"
#include "expanded/data/fishing_spots.hpp"
#include "expanded/data/gemron_models.hpp"
#include "expanded/data/gold_bar.hpp"
#include "expanded/data/gold_statue.hpp"
#include "expanded/data/goro_shirt.hpp"
#include "expanded/data/monster_scripts.hpp"
#include "expanded/data/pink_fire.hpp"
#include "expanded/data/prop_models.hpp"
#include "expanded/data/queens_canal.hpp"
#include "expanded/data/script_damage.hpp"
#include "expanded/data/spirit_cat.hpp"
#include "expanded/data/steel_hammer_head.hpp"
#include "expanded/data/tall_hammer_silver.hpp"
#include "expanded/data/toan_grip.hpp"
#include "expanded/data/town_model.hpp"
#include "expanded/data/wolf_steve.hpp"
#include "expanded/data/xiao_colossus.hpp"

namespace expanded {

namespace {

// What is built, in order, by kind (the log's word for it): a kind's files, or a build of its own.
struct DataKind {
    const char *kind;
    std::vector<DataBuild> (*builds)();
    int (*run)(const std::filesystem::path &data, std::FILE *log) = nullptr;
};

const DataKind kDataKinds[] = {
    {"town model", TownModelBuilds},
    {"boss model", BossModelBuilds},
    {"gemron model", GemronModelBuilds},
    {"spirit cat", SpiritCatModelBuilds},
    {"monster script", MonsterScriptBuilds},
    {"script damage", nullptr, BuildScriptDamage}, // one file from every script in a folder
    {"prop model", PropModelBuilds},
    {"fishing spot", FishingSpotBuilds},
    {"fishing pose", FishingPoseBuilds},
    {"fish swim", FishSwimBuilds},
    {"fish", AddedFishBuilds},
    {"queens canal", QueensCanalBuilds},
    {"dark shrine", DarkShrineBuilds},
    {"weapon model", WolfSteveBuilds},
    {"weapon model", TallHammerSilverBuilds},
    {"effect", SteelHammerHeadBuilds},
    {"effect", ColossusPopBuilds},
    {"effect", PinkFireBuilds},
    {"effect", GoldStatueBuilds},
    {"item", GoldBarBuilds},
    {"look", XiaoColossusBuilds},
    {"character model", ToanGripBuilds},
    {"character model", GoroShirtBuilds},
};

} // namespace

int BuildExpandedData(const std::filesystem::path &data, std::FILE *log) {
    int failures = 0;
    for (const DataKind &kind : kDataKinds) {
        failures += kind.run != nullptr ? kind.run(data, log) : RunDataBuilds(data, kind.kind, kind.builds(), log);
    }
    if (failures == 0) {
        WriteIfChanged(data / kExpandedDataStamp, std::span(reinterpret_cast<const unsigned char *>(kExpandedDataVersion.data()),
                                                            kExpandedDataVersion.size()));
    }
    return failures;
}

bool ExpandedDataCurrent(const std::filesystem::path &data) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(data / kExpandedDataStamp, error)) {
        return false;
    }
    const Bytes stamp = ReadDataFile(data / kExpandedDataStamp);
    return std::string_view(reinterpret_cast<const char *>(stamp.data()), stamp.size()) == kExpandedDataVersion;
}

void BakeExpandedTextures(const std::filesystem::path &data, const TextureBaker &bake, std::FILE *log) {
    namespace fs = std::filesystem;
    const fs::path textures = data / "textures";
    if (!fs::is_directory(textures) || !fs::is_directory(data / "expanded")) {
        return;
    }
    const fs::path stage = fs::temp_directory_path() /
                           std::format("chronicle-expanded-textures-{}", std::chrono::steady_clock::now().time_since_epoch().count());

    struct Remove {
        fs::path path;

        ~Remove() {
            std::error_code error;
            fs::remove_all(path, error);
        }
    } remove{stage};

    fs::create_directories(stage / "raw");
    fs::copy(data / "expanded", stage / "raw" / "expanded", fs::copy_options::recursive);
    bake(stage / "raw", stage / "out");
    const fs::path baked = stage / "out" / "data" / "textures" / "expanded";
    fs::remove_all(textures / "expanded");
    int files = 0;
    if (fs::is_directory(baked)) {
        fs::copy(baked, textures / "expanded", fs::copy_options::recursive);
        for (const fs::directory_entry &entry : fs::recursive_directory_iterator(textures / "expanded")) {
            files += entry.is_regular_file();
        }
    }
    if (log != nullptr) {
        std::fputs(std::format("baked textures: textures/expanded ({} files)\n", files).c_str(), log);
    }
}

int RebuildExpandedData(const std::filesystem::path &data, const TextureBaker &bake, std::FILE *log) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(data / "data.hd2", error)) {
        throw std::runtime_error(std::format("{} is not an extracted data directory (it has no data.hd2)", data.string()));
    }
    int failures = BuildExpandedData(data, log);
    BakeExpandedTextures(data, bake, log);
    std::fputs(std::format("{}\n", failures ? std::format("{} failed", failures) : "done").c_str(), log);
    return failures ? 1 : 0;
}

} // namespace expanded
