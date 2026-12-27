#include "expanded/data/manbo_model.hpp"

#include "expanded/data/manbo_pack.hpp"

namespace expanded {

std::span<const unsigned char> ManboPack() {
    return kManboPack;
}

std::vector<DataBuild> ManboBuilds() {
    return {DataBuild::FromSources("manbo", kManboFile, {}, [](const std::vector<Bytes> &) {
        std::span<const unsigned char> pack = ManboPack();
        return Bytes(pack.begin(), pack.end());
    })};
}

} // namespace expanded
