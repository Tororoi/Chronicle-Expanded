#pragma once

#include <span>

#include "expanded/town/fish_kinds.hpp"
#include "fish.hpp"

namespace expanded {

// The fish Expanded adds to the game's, each at one spot: the Manbo, an ocean sunfish, at East Harbor on an afternoon; the
// Opah, a moonfish, at Yellow Drops at night; the Flap Flap, a cownose ray, one of East Harbor's everyday fish, as
// often as each of the other six; the Tuna, the living fish of the Frozen Tuna, another of them; the Pupfish, a small desert fish, one in ten at Muska Lacka's oasis; the Ika, a firefly
// squid, one of Yellow Drops' everyday fish, whose lights show at night (ika_lights.hpp); and the Moon Ray, a round stingray, another of
// them, whose back always glows (its pack makes it as the liquid of Yellow Drops is made, the spotted skin and a see-through
// yellow film over it, neither taking any light). Each one's model is a pack of its own
// (data/added_fish_models.hpp) with the angling's motions and the swims of the Mardan swords' summon.
inline constexpr int kAnyTime = -1;    // of day
inline constexpr int kInSpotsList = 0; // the fish is in its spot's own list (FishingSpot::fish), not rolled for here

struct AddedFish {
    int         kind;         // fish_kinds.hpp's
    int         spot;         // FishingLoadFish's
    int         time;         // EdGetTime's, or kAnyTime
    int         one_in;       // each fish the spot loads at that time is one of these one time in this, or kInSpotsList
    int         name_message; // its name's number, which message windows insert
    const char *name_key;     // in the language files
    const char *name;         // in English
    const char *file;         // its model
    FishInfo    info;         // its size, points and the game's baits it likes (baits.hpp has Expanded's)
};

std::span<const AddedFish> AddedFishes();

// The kind of a fish loaded as kind at FishingLoadFish's spot, at the time of day (EdGetTime's). None takes a Garayan's place.
int AddedFishKind(int spot, int kind, int time);

// Hooks: a kind's attributes, model and name (a number message windows insert) where the game's tables end: null, null and 0 for a
// kind that is not Expanded's.
const FishInfo *AddedFishInfo(int kind);
char           *AddedFishFile(int kind);
int             AddedFishMessage(int kind);

} // namespace expanded
