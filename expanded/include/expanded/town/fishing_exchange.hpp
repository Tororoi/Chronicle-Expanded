#pragma once

#include <span>

#include "shop.hpp"

namespace expanded {

// The fishing exchange's prizes (exitemlst), and, once Marnia's sunfish quest is done (quests/sunfish.hpp), the Sun for
// kSunPrice after the other gems, before the members' weapons. The exchange reads the list by index, with the weapons'
// places counted from the party: AddedPrizes is how many further down they are.
inline constexpr int kSunPrice = 500, kFirstWeaponPrize = 26;

std::span<FISH_EXCHANGE_ITEM> FishPrizes();
int                           AddedPrizes();

} // namespace expanded
