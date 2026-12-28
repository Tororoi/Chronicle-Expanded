#include "expanded/quests/sunfish.hpp"

#include <string_view>

#include "expanded/town/fish_kinds.hpp"
#include "localize/localize.hpp"

namespace expanded {

using dc::quest::Context;
using dc::quest::Scene;
using dc::quest::Text;

namespace {

constexpr Giver kMarnia = {
    .map_no = kYellowDrops, .npc_id = 8, .name = {.key = "expanded.quest.giver.marnia", .english = "Marnia"}
};
constexpr dc::quest::NpcMatch kPike = {.map_no = kNorune, .npc_id = 5, .mes_file_key = {}};
constexpr dc::quest::NpcMatch kRuty = {.map_no = kQueens, .npc_id = 1, .mes_file_key = {}};
constexpr Text                kPikeName = {.key = "expanded.quest.giver.pike", .english = "Pike"}; // the fishing quests' text

constexpr const char *kQuest = "yd_sunfish";

constexpr Text kRumour = {.key = "expanded.quest.sunfish.rumour",
                          .english = "I heard there is a giant fish that looks like the sun in the seas of Terra. Is that "
                                     "true?"};
constexpr Text kThanks = {.key = "expanded.quest.sunfish.thanks",
                          .english = "Wow! So that's what fish on Terra are like. I never imagined a strange fish like "
                                     "that.{page}"
                                     "I found more sun gems, so in honor of the great sunfish I'll add them to the fishing "
                                     "shop's stock."};

constexpr Text kAskSun = {.key = "expanded.quest.sunfish.ask_sun", .english = "Is there a fish like the sun?"};
constexpr Text kPikeTells = {.key = "expanded.quest.sunfish.pike",
                             .english = "There's no fish that looks like the sun. Are you thinking of a Manbo?{page}"
                                        "They don't really look like the sun but some cultures call them sunfish because "
                                        "of the way they lay on their side at the surface of the water soaking up the "
                                        "sunlight on sunny days.{page}"
                                        "This is a good challenge for a passionate angler such as yourself.{page}"
                                        "Go catch a Manbo and then you can tell your friend all about them from first "
                                        "hand experience!"};
constexpr Text kRutyShrugs = {.key = "expanded.quest.sunfish.ruty",
                              .english = "Sorry {name1}, I've got no idea what you're talking about."};
constexpr Text kAskBait = {.key = "expanded.quest.sunfish.ask_bait", .english = "What bait do Manbos like?"};
constexpr Text kPikeOnBait = {.key = "expanded.quest.sunfish.bait",
                              .english = "What bait do they like? Sorry, I've got no idea. I've never actually caught one "
                                         "myself.{page}"
                                         "I heard they eat jellyfish so I'm not sure how you'd bait a fish that eats gooey "
                                         "foods like that."};

// The tasks, the first broken where the notice has a line of its own.
constexpr Text kFind = {.key = "expanded.quest.sunfish.task.find",
                        .english = "Catch a giant sun fish, whatever that means.\nMaybe a fisherman would know what it means."};
constexpr Text kCatch = {.key = "expanded.quest.sunfish.task.catch", .english = "%1's challenge: Catch a Manbo"};
constexpr Text kTell = {.key = "expanded.quest.sunfish.task.tell", .english = "Tell %1 about the sunfish"};

constexpr int kLongNoticeFrames = 480; // the first task's, two lines to read

std::string_view Stage() {
    const dc::quest::Progress *progress = dc::quest::FindProgress(kQuest);
    return progress != nullptr ? std::string_view(progress->stage) : std::string_view();
}

std::string TaskAt(std::string_view stage) {
    if (stage == "asked") {
        return QuestText(kFind);
    }
    if (stage == "challenge") {
        return LocalizeFormat(QuestText(kCatch), {QuestText(kPikeName)});
    }
    if (stage == "caught") {
        return LocalizeFormat(QuestText(kTell), {QuestText(kMarnia.name)});
    }
    return {};
}

void MoveTo(Context &ctx, std::string_view stage) {
    ctx.SetStage(stage);
    LogQuest(ctx);
    if (const std::string task = TaskAt(stage); !task.empty()) {
        QuestNoticeLater(task, stage == "asked" ? kLongNoticeFrames : kNoticeFrames);
    }
}

void MarniaAsks(Scene &scene) {
    scene.Say(kRumour);
    MoveTo(scene, "asked");
}

void MarniaHears(Scene &scene) {
    if (!scene.AtStage("caught")) {
        scene.Say(kRumour);
        return;
    }
    scene.Say(kThanks);
    MoveTo(scene, "done");
}

void PikeOnTheSun(Scene &scene) {
    scene.Say(kPikeTells);
    MoveTo(scene, "challenge");
}

void RutyOnTheSun(Scene &scene) {
    scene.Say(kRutyShrugs);
}

void PikeOnBait(Scene &scene) {
    scene.Say(kPikeOnBait);
}

} // namespace

std::vector<Text> SunfishTexts() {
    return {kMarnia.name, kRumour, kThanks, kAskSun, kPikeTells, kRutyShrugs, kAskBait, kPikeOnBait, kFind, kCatch, kTell};
}

void RegisterSunfishQuest() {
    dc::quest::Builder quest(kQuest);
    quest.Stages({"hidden", "offered", "asked", "challenge", "caught", "done"})
        .Advance("hidden", dc::quest::GameFlagSet(kSunTradedFlag), "offered")
        .Option(kPike, dc::quest::AtStage("asked"), kAskSun, PikeOnTheSun)
        .Option(kRuty, dc::quest::AtStage("asked"), kAskSun, RutyOnTheSun)
        .Option(kPike, dc::quest::AtStage("challenge"), kAskBait, PikeOnBait);
    dc::quest::Register(Offers(quest, kMarnia, {"offered"}, MarniaAsks, {"asked", "challenge", "caught"}, MarniaHears).Build());
}

void SunfishCatch(int fish_kind) {
    if (fish_kind != fish::kManbo) {
        return;
    }
    dc::quest::Act(kQuest, [](Context &ctx) {
        if (ctx.AtStage("challenge")) {
            MoveTo(ctx, "caught");
        }
    });
}

const Giver &Marnia() {
    return kMarnia;
}

std::string SunfishTask() {
    std::string task = TaskAt(Stage());
    for (char &c : task) {
        c = c == '\n' ? ' ' : c;
    }
    return task;
}

bool SunfishCaught() {
    return Stage() == "caught";
}

bool SunfishDone() {
    return Stage() == "done";
}

} // namespace expanded
