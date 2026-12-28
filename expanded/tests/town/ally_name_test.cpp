#include <gtest/gtest.h>

#include "clsmes.hpp"
#include "editground.hpp"
#include "editloop.hpp"
#include "expanded/town/ally.hpp"
#include "expanded/town/ally_name.hpp"
#include "savedata.hpp"
#include "test_support.hpp"

namespace {

constexpr int kUngaga = 4, kBrownboo = 14, kGalleryOfTime = 38;

} // namespace

TEST(AllyName, TheTownsPeopleCallWhoeverWalksTheTownByName) {
    for (int walking = 0; walking < 6; walking++) {
        EXPECT_EQ(expanded::TalkNames(TOWN_NORUNE, 172, walking), walking); // Carl: ..., this is great!
        EXPECT_EQ(expanded::TalkNames(kBrownboo, 24, walking), walking);
    }
}

TEST(AllyName, ALineThatSpeaksOfToanKeepsHisName) {
    EXPECT_EQ(expanded::TalkNames(kBrownboo, 23, kUngaga), 0); // he went along with him and his friends
    EXPECT_EQ(expanded::TalkNames(kGalleryOfTime, 211, kUngaga), 0);
    // The same message of another town is another line.
    EXPECT_EQ(expanded::TalkNames(TOWN_NORUNE, 23, kUngaga), kUngaga);
}

TEST(AllyName, OnlyToansNameInTheTownsTalkEverChanges) {
    expanded::TownAllyReset();
    for (int chara = 0; chara < 6; chara++) {
        EXPECT_EQ(expanded::NamedInTalk(EditMes1, 40, chara), chara);
        EXPECT_EQ(expanded::NamedInTalk(EditEventMes1, 40, chara), chara);
        EXPECT_EQ(expanded::NamedInTalk(ClsMes(), 40, chara), chara);
    }
}

TEST(AllyName, ExpandedsLinesThatMeanToanNameHim) {
    expanded::test::TestSave save;
    EXPECT_EQ(expanded::NamingToan("Only {name1} is able to fish here."), "Only Toan is able to fish here.");
    EXPECT_EQ(expanded::NamingToan("{name1}, as {name1}, not {name2}"), "Toan, as Toan, not {name2}");
    EXPECT_EQ(expanded::NamingToan("nobody"), "nobody");
}
