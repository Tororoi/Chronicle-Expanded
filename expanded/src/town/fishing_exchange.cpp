#include "expanded/town/fishing_exchange.hpp"

#include <algorithm>
#include <array>
#include <iterator>

#include "expanded/quests/sunfish.hpp"
#include "itemdata.hpp"

namespace expanded {

std::span<FISH_EXCHANGE_ITEM> FishPrizes() {
    if (!SunfishDone()) {
        return exitemlst;
    }
    static std::array<FISH_EXCHANGE_ITEM, std::size(exitemlst) + 1> prizes;
    auto                                                            at = std::copy_n(exitemlst, kFirstWeaponPrize, prizes.begin());
    *at++ = {ITEM_ATTACH_SUN, kSunPrice};
    std::copy(exitemlst + kFirstWeaponPrize, std::end(exitemlst), at);
    return prizes;
}

int AddedPrizes() {
    return SunfishDone() ? 1 : 0;
}

} // namespace expanded
