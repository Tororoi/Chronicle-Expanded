#pragma once

#include <string>
#include <vector>

#include "expanded/quests/givers.hpp"

namespace expanded {

// Marnia's sunfish: once she has traded her Sun for the Clay Doll (the game's own event, which sets kSunTradedFlag), she
// asks after a giant fish that looks like the sun. Pike knows it for a Manbo, which the player then catches and tells her
// of; from then on the fishing exchange has the Sun (town/fishing_exchange.hpp).
//
//   hidden  -- the Sun traded -->  offered  -- asked -->  asked  -- Pike asked -->  challenge  -- a Manbo caught -->
//   caught  -- Marnia told -->  done
//
// Each step's task is shown at the bottom of the screen once its conversation, or the catch's message, has closed
// (QuestNoticeLater), and in the quest tracker while it stands. Pike's lines are choices of their own, apart from his
// fishing quests'. Ruty, of Queens' fish store, can be asked as Pike can, and knows nothing of it.
inline constexpr int kSunTradedFlag = 45; // game flag

void RegisterSunfishQuest();

// Every text the quest shows.
std::vector<dc::quest::Text> SunfishTexts();

// Hook: a fish caught (ED_FISHING_MES_EVALUATE).
void SunfishCatch(int fish_kind);

// Marnia, and the quest for the tracker: its task as it stands (empty when it is not under way), and whether only the
// telling is left.
const Giver &Marnia();
std::string  SunfishTask();
bool         SunfishCaught();

// Whether Marnia has put her Suns in the fishing exchange.
bool SunfishDone();

} // namespace expanded
