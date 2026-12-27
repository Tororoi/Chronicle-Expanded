#include "expanded/data/added_fish_models.hpp"

#include <span>

#include "expanded/data/added_fish_packs.hpp"

namespace expanded {

namespace {

DataBuild AsItIs(const char *name, const char *file, std::span<const unsigned char> pack) {
    return DataBuild::FromSources(name, file, {}, [pack](const std::vector<Bytes> &) { return Bytes(pack.begin(), pack.end()); });
}

} // namespace

std::vector<DataBuild> AddedFishBuilds() {
    return {AsItIs("manbo", kManboFile, kManboPack), AsItIs("opah", kOpahFile, kOpahPack)};
}

} // namespace expanded
