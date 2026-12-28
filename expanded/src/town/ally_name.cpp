#include "expanded/town/ally_name.hpp"

#include <algorithm>
#include <string_view>
#include <utility>
#include <vector>

#include "clsmes.hpp"
#include "editloop.hpp"
#include "expanded/town/ally.hpp"
#include "gameutil.hpp"
#include "main.hpp"
#include "savedata.hpp"
#include "text/gametext.hpp"

namespace expanded {

namespace {

constexpr int kNameLength = 11; // the most a name holds, as ClsMes reads one

// The game's lines that speak of Toan, not to the player: MapNo and message.
struct Line {
    int map_no, message;

    bool operator==(const Line &) const = default;
};

constexpr Line kOfToan[] = {
    {3,  109 }, // Muska Lacka, a house: he is someone we can trust
    {13, 3006}, // Brownboo's Treant: he gets a reward, and I get nothing?
    {14, 23  }, // Brownboo: went along with him and his friends
    {38, 210 }, // the Gallery of Time: him? You mean...
    {38, 211 },
    {38, 216 },
    {42, 21  }, // Ungaga weak, him strong
    {42, 204 },
    {42, 207 },
};

} // namespace

int TalkNames(int map_no, int mes_no, int walking) {
    return std::ranges::contains(kOfToan, Line{map_no, mes_no}) ? 0 : walking;
}

int NamedInTalk(const ClsMes &mes, int mes_no, int chara) {
    const bool town = &mes == &EditMes1 || &mes == &EditEventMes1;
    return chara == 0 && town ? TalkNames(MapNo, mes_no, TownAllyCurrent()) : chara;
}

std::string ToanName() {
    const s16 *name = SaveData != nullptr ? SaveData->GetCharaName(0) : nullptr;
    if (name == nullptr || name[0] == 0) {
        return "Toan";
    }
    // The name entry's codes, each the game's text code it shows as.
    std::vector<s16> codes;
    for (int i = 0; i < kNameLength && name[i] != 0; ++i) {
        codes.push_back(static_cast<s16>(NameRegistCodeJtoE(static_cast<u16>(name[i]) - 1)));
    }
    codes.push_back(MES_CODE_END);
    return GameTextDecode(codes.data());
}

std::string NamingToan(std::string text) {
    constexpr std::string_view kTag = "{name1}";
    const std::string          name = ToanName();
    for (std::size_t at = text.find(kTag); at != std::string::npos; at = text.find(kTag, at + name.size())) {
        text.replace(at, kTag.size(), name);
    }
    return text;
}

} // namespace expanded
