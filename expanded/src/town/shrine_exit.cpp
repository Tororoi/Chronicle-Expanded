#include "dungeon.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <vector>

#include "clsmes.hpp"
#include "data/data_read.hpp"
#include "dun/gameloop.hpp"
#include "editloop.hpp"
#include "expanded/data/dark_shrine.hpp"
#include "expanded/town/shrine_exit.hpp"
#include "gameutil.hpp"
#include "main.hpp"
#include "mainselect.hpp"
#include "menu_misc.hpp"
#include "savedata.hpp"
#include "userstatus.hpp"

namespace expanded {

bool InShrine() {
    return MapNo == kShrineMap;
}

void ShrineExitWindowOpen() {
    // The dungeons' system messages, kept: the two windows read from them. The European disc has no US English's.
    static std::vector<std::uint8_t> messages;
    constexpr const char            *kMessages = "dun/message/ww_mes/dunmsd00_{}.mes";
    messages.clear();
    if (!DataReadReadFile(std::format(kMessages, LanguageCode).c_str(), messages) && !DataReadReadFile(std::format(kMessages, 2).c_str(), messages)) {
        return;
    }
    // As the dungeons lay theirs (DngMes1 and DngMes2).
    static ClsMes title, choice;
    for (ClsMes *mes : {&title, &choice}) {
        mes->Preset(MES_PRESET_SYSTEM);
        mes->page_arrow = false;
        mes->centre_rows = true;
        mes->tex_block = 26;
        mes->stay_frame = mes == &choice;
        mes->columns = 15;
        mes->rows = 3;
        mes->char_width = 11;
        mes->char_height = 22;
        mes->style = MES_EDGE_NONE;
        mes->tex_buff = mes == &choice ? MesWinTexBuff_01 : MesWinTexBuff_02;
        mes->SetBuff(reinterpret_cast<short *>(messages.data()));
        mes->SetBuff_system(SystemMes);
    }
    UserStatus = SaveData->GetDngStatus();
    UserStatus->cur_georama = DUNGEON_GALLERY_OF_TIME;
    DngEscapeMsgInit(&title, &choice, 0);
}

int ShrineExitWindowLoop() {
    const int answer = DngEscapeMsgLoop();
    if (answer == 2) {
        s8 &reached = SaveData->GetDngStatus()->floor_reached[DUNGEON_GALLERY_OF_TIME];
        reached = std::max(reached, static_cast<s8>(kFloorAfterShrine));
    }
    return answer;
}

} // namespace expanded
