#pragma once

#include "expanded/town/fish_kinds.hpp"
#include "fish.hpp"

namespace expanded {

// The Manbo, an ocean sunfish: a fish Expanded adds to the game's, at East Harbor on an afternoon. Its model is a pack
// of its own (data/manbo_model.hpp) with the angling's motions and the swims of the Mardan swords' summon.

// Each fish East Harbor loads on an afternoon (ED_TIME_DAY) is a Manbo one time in this, as the Garayan spots draw a
// Garayan.
inline constexpr int kManboOneIn = 20;

// Its attributes: a Baron Garayan's sizes, 50 to 100 FP; it goes for the Gooey Peach, and a little for the Evy.
const FishInfo &ManboInfo();

// The kind of a fish loaded as kind at FishingLoadFish's spot, at the time of day (EdGetTime's).
int ManboFishKind(int spot, int kind, int time);

// Hooks: a kind's attributes, model and name (a number message windows insert) where the game's tables end: null, null and 0 for a
// kind that is not Expanded's.
const FishInfo *AddedFishInfo(int kind);
char           *AddedFishFile(int kind);
int             AddedFishMessage(int kind);

} // namespace expanded
