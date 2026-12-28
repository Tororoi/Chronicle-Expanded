// gtest before the game headers, whose one-letter macros it cannot stand.
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "expanded/quests/quests.hpp"
#include "expanded/quests/sunfish.hpp"
#include "expanded/quests/tracker.hpp"
#include "expanded/town/fish_kinds.hpp"
#include "expanded/town/fishing_exchange.hpp"
#include "itemdata.hpp"
#include "quests/quest_test.hpp"
#include "shop.hpp"

namespace expanded::test {

namespace {

const Giver kPike = {.map_no = kNorune, .npc_id = 5, .name = {}};
const Giver kRuty = {.map_no = kQueens, .npc_id = 1, .name = {}};

constexpr const char *kOffer = "Got anything for me?", *kAbout = "About the quest.";
constexpr const char *kAskSun = "Is there a fish like the sun?", *kAskBait = "What bait do Manbos like?";
constexpr const char *kFind = "Catch a giant sun fish, whatever that means. Maybe a fisherman would know what it means.";
constexpr const char *kCatch = "Pike's challenge: Catch a Manbo", *kTell = "Tell Marnia about the sunfish";

class SunfishQuest : public QuestTest {
protected:
    void SetUp() override {
        QuestTest::SetUp();
        RegisterQuests();
        QuestNotice("");
    }

    void TearDown() override {
        QuestNoticeStep(true); // none left waiting
        QuestNotice("");
        QuestTest::TearDown();
    }

    // The task on screen once the player is free.
    static std::string Shown() {
        QuestNoticeStep(true);
        return QuestNoticeShown();
    }

    // The tracker's only quest's task.
    static std::string Tracked() {
        const std::vector<TrackedQuest> quests = TrackedQuests();
        return quests.size() == 1 ? quests[0].task : std::string();
    }
};

TEST_F(SunfishQuest, NothingUntilMarniaHasTradedHerSun) {
    EXPECT_FALSE(Offered(Marnia(), kOffer));
    game.game_flags[kSunTradedFlag] = true;
    EXPECT_TRUE(Offered(Marnia(), kOffer));
    EXPECT_FALSE(Offered(kPike, kAskSun));
    EXPECT_TRUE(TrackedQuests().empty());
}

TEST_F(SunfishQuest, EachStepSaysItsLineAndSetsTheNextTask) {
    game.game_flags[kSunTradedFlag] = true;
    std::string said = Ask(Marnia(), kOffer);
    EXPECT_NE(said.find("looks like the sun"), std::string::npos) << said;
    EXPECT_EQ(Tracked(), kFind);
    EXPECT_EQ(Shown(), "Catch a giant sun fish, whatever that means.\nMaybe a fisherman would know what it means.");
    EXPECT_FALSE(Offered(Marnia(), kOffer));
    EXPECT_TRUE(Offered(Marnia(), kAbout));

    // A Manbo before Pike has told of it does not count.
    SunfishCatch(fish::kManbo);
    EXPECT_EQ(Stage("yd_sunfish"), "asked");

    said = Ask(kRuty, kAskSun);
    EXPECT_NE(said.find("no idea what you're talking about"), std::string::npos) << said;
    EXPECT_EQ(Stage("yd_sunfish"), "asked");

    said = Ask(kPike, kAskSun);
    EXPECT_NE(said.find("Are you thinking of a Manbo?"), std::string::npos) << said;
    EXPECT_EQ(Tracked(), kCatch);
    EXPECT_EQ(Shown(), kCatch);
    EXPECT_FALSE(Offered(kPike, kAskSun));
    EXPECT_FALSE(Offered(kRuty, kAskSun));

    for (int i = 0; i < 2; i++) {
        said = Ask(kPike, kAskBait);
        EXPECT_NE(said.find("I've got no idea"), std::string::npos) << said;
    }

    SunfishCatch(fish::kBobo);
    EXPECT_EQ(Stage("yd_sunfish"), "challenge");
    SunfishCatch(fish::kManbo);
    EXPECT_EQ(Tracked(), kTell);
    EXPECT_EQ(Shown(), kTell);
    EXPECT_FALSE(Offered(kPike, kAskBait));
    ASSERT_EQ(TrackedQuests().size(), 1U);
    EXPECT_TRUE(TrackedQuests()[0].complete);
    EXPECT_EQ(TrackedQuests()[0].giver, "Marnia");
    EXPECT_EQ(TrackedQuests()[0].town, "Yellow Drops");
    EXPECT_EQ(TrackedQuests()[0].item, ITEM_ATTACH_SUN);

    EXPECT_FALSE(SunfishDone());
    said = Ask(Marnia(), kAbout);
    EXPECT_NE(said.find("So that's what fish on Terra are like"), std::string::npos) << said;
    EXPECT_TRUE(SunfishDone());
    EXPECT_TRUE(TrackedQuests().empty());
    EXPECT_FALSE(Offered(Marnia(), kAbout));
    EXPECT_FALSE(Offered(Marnia(), kOffer));
}

TEST_F(SunfishQuest, ATasksNoticeWaitsForTheConversationToClose) {
    QuestNoticeLater("task");
    QuestNoticeStep(false);
    EXPECT_EQ(QuestNoticeShown(), "");
    QuestNoticeStep(true);
    EXPECT_EQ(QuestNoticeShown(), "task");
    // Once.
    QuestNotice("another");
    QuestNoticeStep(true);
    EXPECT_EQ(QuestNoticeShown(), "another");
}

TEST_F(SunfishQuest, TheExchangeHasTheSunOnceItIsDone) {
    EXPECT_EQ(FishPrizes().data(), exitemlst);
    EXPECT_EQ(AddedPrizes(), 0);
    dc::quest::Act("yd_sunfish", [](dc::quest::Context &ctx) { ctx.SetStage("done"); });
    const auto prizes = FishPrizes();
    ASSERT_EQ(prizes.size(), std::size(exitemlst) + 1);
    EXPECT_EQ(AddedPrizes(), 1);
    // After the gems; every other prize as it was, the weapons' and the Mardan Eins's places one further down.
    EXPECT_EQ(prizes[kFirstWeaponPrize - 1].item_no, ITEM_ATTACH_TURQUOISE);
    EXPECT_EQ(prizes[kFirstWeaponPrize].item_no, ITEM_ATTACH_SUN);
    EXPECT_EQ(prizes[kFirstWeaponPrize].price, 500);
    for (std::size_t i = 0; i < std::size(exitemlst); i++) {
        const auto &prize = prizes[i + (i >= kFirstWeaponPrize ? 1 : 0)];
        EXPECT_EQ(prize.item_no, exitemlst[i].item_no) << i;
        EXPECT_EQ(prize.price, exitemlst[i].price) << i;
    }
    EXPECT_EQ(prizes[0x20 + AddedPrizes()].item_no, ITEM_WEAPON_MARDAN_EINS);
}

} // namespace

} // namespace expanded::test
