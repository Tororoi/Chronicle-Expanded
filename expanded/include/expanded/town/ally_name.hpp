#pragma once

#include <string>

namespace dc::game {
class ClsMes;
} // namespace dc::game

namespace expanded {

// The people of the towns call the player by the name of the party member who walks the town (TownAllyCurrent), where the
// game, whose player is always Toan there, has them say his ({name1}).
//
// Hook: the message window laying out {name<chara + 1>} of message mes_no: the party member to name. An ally's own for
// Toan in the town's talk and event windows, but for the lines that speak of him to someone else (kOfToan); chara
// anywhere else, so an item's owner and the menus name whom they did.
int NamedInTalk(const dc::game::ClsMes &mes, int mes_no, int chara);

// Whom message mes_no of the town map_no names where it has Toan's name, with walking the member who walks it.
int TalkNames(int map_no, int mes_no, int walking);

// Toan's name as the player gave it, for Expanded's town lines that mean him whoever hears them: a text's {name1} there is
// the player spoken to.
std::string ToanName();

// text with {name1} as Toan's name.
std::string NamingToan(std::string text);

} // namespace expanded
