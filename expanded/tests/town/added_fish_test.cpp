#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "character.hpp"
#include "editloop3.hpp"
#include "expanded/core/menu_text.hpp"
#include "expanded/core/random.hpp"
#include "expanded/data/added_fish_models.hpp"
#include "expanded/data/chr_pack.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/data/model_parts.hpp"
#include "expanded/town/added_fish.hpp"
#include "expanded/town/baits.hpp"
#include "expanded/town/fishing.hpp"
#include "expanded/town/ika_lights.hpp"
#include "expanded/weapons/toan/mardan_eins.hpp"
#include "fish.hpp"
#include "fishing.hpp"
#include "framevu1.hpp"
#include "itemdata.hpp"
#include "savedata.hpp"
#include "shop.hpp"
#include "test_support.hpp"

namespace {

namespace fish = expanded::fish;

constexpr int kEastHarbor = 3, kOasis = 4, kYellowDrops = 7;
constexpr int kTries = 20000;
constexpr int kEyeSheetColours = 64;

// How many of kTries fish loaded at the spot at that time are kind.
int Loaded(int kind, int spot, int time) {
    int loaded = 0;
    for (int i = 0; i < kTries; i++) {
        loaded += expanded::AddedFishKind(spot, fish::kBobo, time) == kind;
    }
    return loaded;
}

// A Hamahama's pack with only its sheet, each texel's colour of so many (few of them in an eye, unless there are 256), and colour n's red n.
expanded::Bytes HamahamaSheet(int colours = 256) {
    constexpr int   kSide = 256;
    expanded::Bytes pixels(kSide * kSide), clut(256 * 4, 0x80), tim(expanded::tim8::kPicture + expanded::tim8::kHeader);
    for (int i = 0; i < kSide * kSide; i++) {
        pixels[i] = static_cast<unsigned char>((7 * (i % kSide) + 13 * (i / kSide)) % colours);
    }
    for (int i = 0; i < 256; i++) {
        clut[expanded::tim8::Csm1(i) * 4] = static_cast<unsigned char>(i);
    }
    std::ranges::copy(std::string_view("TIM2"), tim.begin());
    tim[expanded::tim8::kPicture + expanded::tim8::kType] = expanded::tim8::kType8;
    expanded::Set16(tim, expanded::tim8::kPicture + expanded::tim8::kHeaderSize, expanded::tim8::kHeader);
    expanded::ImgBank bank{
        .magic = {'I', 'M', '2', 0}
    };
    bank.entries.emplace_back("f14a", expanded::tim8::Build(tim, kSide, kSide, expanded::tim8::Swizzle(pixels, kSide, kSide), clut));
    std::vector<expanded::ChrRecord> records;
    records.push_back(expanded::ChrRecord::Make("f14a.img", bank.Build()));
    return expanded::ChrPack::Build(std::move(records));
}

double Share(int kind, int spot, int time) {
    return Loaded(kind, spot, time) / static_cast<double>(kTries);
}

// kind likes item so much and no other bait, the game's or Expanded's.
void ExpectLikes(int kind, const std::map<int, float> &likes) {
    const FishInfo &info = *GetFishInfo(kind);
    for (int item : {ITEM_FRUIT_OF_EDEN, ITEM_CHEESE}) {
        EXPECT_EQ(expanded::BaitAffinity(info, expanded::ExtraBaitType(item)), likes.contains(item) ? likes.at(item) : 0.0f) << item;
    }
    for (int bait = 0; bait < FISH_FOOD_KIND_COUNT; bait++) {
        const int item = esa_info[bait].item_no;
        EXPECT_EQ(expanded::BaitAffinity(info, bait), likes.contains(item) ? likes.at(item) : 0.0f) << item;
    }
}

} // namespace

TEST(AddedFish, EachComesAtItsSpotAndTimeAlone) {
    expanded::SeedModRandom(1);
    EXPECT_NEAR(Share(fish::kManbo, kEastHarbor, ED_TIME_DAY), 0.05, 0.006);
    EXPECT_NEAR(Share(fish::kOpah, kYellowDrops, ED_TIME_NIGHT), 0.10, 0.008);
    for (int time : {ED_TIME_EVENING, ED_TIME_NIGHT, ED_TIME_MORNING}) {
        EXPECT_NEAR(Share(fish::kFlapFlap, kEastHarbor, time), 1.0 / 7.0, 0.01) << time;
        EXPECT_NEAR(Share(fish::kTuna, kEastHarbor, time), 1.0 / 7.0, 0.01) << time;
    }
    for (int time : {ED_TIME_DAY, ED_TIME_EVENING, ED_TIME_NIGHT, ED_TIME_MORNING}) {
        EXPECT_NEAR(Share(fish::kPupfish, kOasis, time), 0.10, 0.008) << time;
    }
    EXPECT_EQ(Loaded(fish::kIka, kYellowDrops, ED_TIME_DAY), 0); // in the spot's own list
    EXPECT_EQ(Loaded(fish::kMoonRay, kYellowDrops, ED_TIME_DAY), 0);
    for (const expanded::AddedFish &added : expanded::AddedFishes()) {
        for (int spot = 0; spot <= 8; spot++) {
            for (int time : {ED_TIME_DAY, ED_TIME_EVENING, ED_TIME_NIGHT, ED_TIME_MORNING}) {
                if (spot != added.spot || (added.time != expanded::kAnyTime && time != added.time)) {
                    EXPECT_EQ(Loaded(added.kind, spot, time), 0) << added.name << " " << spot << " " << time;
                }
            }
        }
    }
}

TEST(AddedFish, NoneTakesAGarayansPlace) {
    expanded::SeedModRandom(1);
    for (int i = 0; i < 1000; i++) {
        for (int garayan : fish::kGarayans) {
            EXPECT_EQ(expanded::AddedFishKind(kOasis, garayan, ED_TIME_DAY), garayan);
        }
    }
}

// East Harbor's roll is one of five; the Flap Flap takes a sixth of each, so all six come as often.
TEST(AddedFish, EastHarborsSevenEverydayFishComeEquallyOften) {
    expanded::SeedModRandom(1);
    std::map<int, int> loaded;
    for (int i = 0; i < 7 * kTries; i++) {
        constexpr int kHarbor[] = {fish::kBobo, fish::kKaiji, fish::kGobbler, fish::kBon, fish::kHamahama};
        loaded[expanded::AddedFishKind(kEastHarbor, kHarbor[i % 5], ED_TIME_NIGHT)]++;
    }
    EXPECT_EQ(loaded.size(), 7u);
    for (const auto &[kind, count] : loaded) {
        EXPECT_NEAR(count, kTries, kTries * 0.03) << kind;
    }
}

TEST(AddedFish, TheManboIsTheSizeOfABaronGarayanAndPaysFiftyToAHundred) {
    const FishInfo *manbo = GetFishInfo(fish::kManbo), *baron = GetFishInfo(fish::kBaronGarayan);
    ASSERT_NE(manbo, nullptr);
    EXPECT_EQ(manbo->min_size, baron->min_size);
    EXPECT_EQ(manbo->max_size, baron->max_size);
    EXPECT_EQ(FishPoints(*manbo, manbo->min_size), 50);
    EXPECT_EQ(FishPoints(*manbo, manbo->max_size), 100);
}

TEST(AddedFish, TheOpahIsAHundredToTwoHundredAndPaysFortyToEighty) {
    const FishInfo *opah = GetFishInfo(fish::kOpah);
    ASSERT_NE(opah, nullptr);
    EXPECT_EQ(opah->min_size, 10.0f); // tens of cm
    EXPECT_EQ(opah->max_size, 20.0f);
    EXPECT_EQ(FishPoints(*opah, opah->min_size), 40);
    EXPECT_EQ(FishPoints(*opah, opah->max_size), 80);
}

TEST(AddedFish, TheFlapFlapIsEightyToAHundredAndFortyAndPaysTwentyToFifty) {
    const FishInfo *flap_flap = GetFishInfo(fish::kFlapFlap);
    ASSERT_NE(flap_flap, nullptr);
    EXPECT_EQ(flap_flap->min_size, 8.0f); // tens of cm
    EXPECT_EQ(flap_flap->max_size, 14.0f);
    EXPECT_EQ(FishPoints(*flap_flap, flap_flap->min_size), 20);
    EXPECT_EQ(FishPoints(*flap_flap, flap_flap->max_size), 50);
}

TEST(AddedFish, ThePupfishIsTwentyToFiftyAndPaysFiftyToAHundredAndFifty) {
    const FishInfo *pupfish = GetFishInfo(fish::kPupfish);
    ASSERT_NE(pupfish, nullptr);
    EXPECT_EQ(pupfish->min_size, 2.0f); // tens of cm
    EXPECT_EQ(pupfish->max_size, 5.0f);
    EXPECT_EQ(FishPoints(*pupfish, pupfish->min_size), 50);
    EXPECT_EQ(FishPoints(*pupfish, pupfish->max_size), 150);
}

TEST(AddedFish, TheIkaIsEightyToAHundredAndFortyAndPaysThirtyToSixty) {
    const FishInfo *ika = GetFishInfo(fish::kIka);
    ASSERT_NE(ika, nullptr);
    EXPECT_EQ(ika->min_size, 8.0f); // tens of cm
    EXPECT_EQ(ika->max_size, 14.0f);
    EXPECT_EQ(FishPoints(*ika, ika->min_size), 30);
    EXPECT_EQ(FishPoints(*ika, ika->max_size), 60);
}

TEST(AddedFish, TheTunaIsAHundredAndTwentyToTwoHundredAndFiftyAndPaysFiftyToAHundred) {
    const FishInfo *tuna = GetFishInfo(fish::kTuna);
    ASSERT_NE(tuna, nullptr);
    EXPECT_EQ(tuna->min_size, 12.0f); // tens of cm
    EXPECT_EQ(tuna->max_size, 25.0f);
    EXPECT_EQ(FishPoints(*tuna, tuna->min_size), 50);
    EXPECT_EQ(FishPoints(*tuna, tuna->max_size), 100);
}

TEST(AddedFish, TheMoonRayIsEightyToAHundredAndSixtyAndPaysFortyToEighty) {
    const FishInfo *ray = GetFishInfo(fish::kMoonRay);
    ASSERT_NE(ray, nullptr);
    EXPECT_EQ(ray->min_size, 8.0f); // tens of cm
    EXPECT_EQ(ray->max_size, 16.0f);
    EXPECT_EQ(FishPoints(*ray, ray->min_size), 40);
    EXPECT_EQ(FishPoints(*ray, ray->max_size), 80);
}

// Its back is made as the liquid of Yellow Drops is, of two parts that take no light (the names' c): the spotted skin, and over it a
// see-through film of one yellow, with a picture of its own.
TEST(AddedFish, TheMoonRaysPackHasItsBackInTwoLayers) {
    std::vector<expanded::DataBuild> builds = expanded::AddedFishBuilds();
    const auto                       build = std::ranges::find(builds, std::string(expanded::kMoonRayFile), &expanded::DataBuild::target);
    ASSERT_NE(build, builds.end());
    const expanded::ChrPack pack = expanded::ChrPack::Parse(build->build([](std::string_view) { return expanded::Bytes{}; }));
    const std::string       model = expanded::ToText(pack.Require("f29a.mds").Payload());
    const std::string       cfg = expanded::ToText(pack.Require("info.cfg").Payload());
    EXPECT_NE(model.find("back__cf"), std::string::npos);
    EXPECT_NE(model.find("film__a01cfz"), std::string::npos);
    EXPECT_FALSE(expanded::ImgBank::Parse(pack.Require("f29a.img").Payload()).Block("f29a_l").empty());
    EXPECT_NE(cfg.find("ALLOC_DBUFF \"back\""), std::string::npos);
    EXPECT_NE(cfg.find("ALLOC_DBUFF \"film\""), std::string::npos);
}

// Its lights are a part of their own, hidden as the pack loads (the name's v), added over the skin with a picture of their own.
TEST(AddedFish, TheIkasPackHasItsLightsHidden) {
    std::vector<expanded::DataBuild> builds = expanded::AddedFishBuilds();
    const auto                       build = std::ranges::find(builds, std::string(expanded::kIkaFile), &expanded::DataBuild::target);
    ASSERT_NE(build, builds.end());
    const expanded::ChrPack pack = expanded::ChrPack::Parse(build->build([](std::string_view) { return expanded::Bytes{}; }));
    EXPECT_NE(expanded::ToText(pack.Require("f25a.mds").Payload()).find("lights__cappzv"), std::string::npos);
    EXPECT_FALSE(expanded::ImgBank::Parse(pack.Require("f25a.img").Payload()).Block("f25a_l").empty());
    EXPECT_NE(expanded::ToText(pack.Require("info.cfg").Payload()).find("ALLOC_DBUFF \"lights\""), std::string::npos);
}

TEST(AddedFish, TheIkasLightsShowAtNightAlone) {
    expanded::test::TestSave save;
    CCharacter               ika;
    CFrameVu1                root, lights;
    root.Initialize();
    lights.Initialize();
    std::snprintf(lights.name, sizeof(lights.name), "lights__cappzv");
    lights.SetParent(&root);
    ika.Initialize();
    ika.frame = &root;
    for (float hour = 0.0f; hour < 24.0f; hour += 0.5f) {
        SaveData->SetNowTime(hour);
        expanded::IkaLightsStep(ika);
        EXPECT_EQ((lights.attr.draw_on & 1) != 0, EdGetTime(hour) == ED_TIME_NIGHT) << hour;
        EXPECT_EQ(ika.fade[0], EdGetTime(hour) == ED_TIME_NIGHT ? expanded::kIkaLitSkin : 1.0f) << hour;
    }
    ika.frame = nullptr;
    expanded::IkaLightsStep(ika); // not loaded yet
}

TEST(AddedFish, TheBaitsTheyLike) {
    ExpectLikes(fish::kManbo, {
                                  {ITEM_GOOEY_PEACH, 1.0f},
                                  {ITEM_EVY,         0.2f}
    });
    ExpectLikes(fish::kOpah, {
                                 {ITEM_THROBBING_CHERRY, 1.0f},
                                 {ITEM_CHEESE,           0.5f}
    });
    ExpectLikes(fish::kFlapFlap, {
                                     {ITEM_EVY,         1.0f},
                                     {ITEM_PETITE_FISH, 0.5f},
                                     {ITEM_BOMB_NUTS,   0.2f}
    });
    ExpectLikes(fish::kIka, {
                                {ITEM_PETITE_FISH, 1.0f},
                                {ITEM_EVY,         0.5f},
                                {ITEM_GOOEY_PEACH, 0.5f},
                                {ITEM_BOMB_NUTS,   0.5f},
                                {ITEM_CHEESE,      0.5f}
    });
    ExpectLikes(fish::kTuna, {
                                 {ITEM_PETITE_FISH,      1.0f},
                                 {ITEM_THROBBING_CHERRY, 1.0f},
                                 {ITEM_EVY,              0.2f}
    });
    ExpectLikes(fish::kMoonRay, {
                                    {ITEM_CHEESE,      1.0f},
                                    {ITEM_EVY,         0.5f},
                                    {ITEM_PRICKLY,     0.5f},
                                    {ITEM_PETITE_FISH, 0.2f}
    });
    std::map<int, float> pupfish{
        {ITEM_CHEESE, 0.5f}
    };
    for (const EsaInfo &bait : esa_info) {
        pupfish[bait.item_no] = 0.5f;
    }
    pupfish[ITEM_MIMI] = pupfish[ITEM_PRICKLY] = 1.0f;
    pupfish.erase(ITEM_POISONOUS_APPLE);
    ExpectLikes(fish::kPupfish, pupfish);
}

TEST(AddedFish, HaveNamesOfTheirOwnAndNoKindFollowsThem) {
    std::set<int> messages;
    for (const expanded::AddedFish &added : expanded::AddedFishes()) {
        EXPECT_EQ(GetFishMsgNo(added.kind), added.name_message);
        EXPECT_NE(expanded::InsertedName(added.name_message), nullptr) << added.name;
        EXPECT_TRUE(messages.insert(added.name_message).second) << added.name;
    }
    EXPECT_EQ(std::ssize(messages), fish::kKindCount - fish::kFirstAdded);
    EXPECT_EQ(expanded::InsertedName(GetFishMsgNo(fish::kBaronGarayan)), nullptr); // the disc's own
    EXPECT_EQ(GetFishMsgNo(fish::kKindCount), 0);
    EXPECT_EQ(GetFishInfo(fish::kKindCount), nullptr);
    EXPECT_EQ(GetFishFileName(fish::kKindCount), nullptr);
}

// Angled and summoned from the one pack: the seven motions of an angling model, then the three swims; its model, weights
// and picture beside them.
TEST(AddedFish, EachPackHasEveryMotion) {
    std::vector<expanded::DataBuild> builds = expanded::AddedFishBuilds();
    ASSERT_EQ(builds.size(), expanded::AddedFishes().size());
    for (std::size_t i = 0; i < builds.size(); i++) {
        const expanded::AddedFish &added = expanded::AddedFishes()[i];
        ASSERT_NE(GetFishFileName(added.kind), nullptr);
        EXPECT_STREQ(GetFishFileName(added.kind), added.file);
        EXPECT_EQ(expanded::FishSwimFile(GetFishFileName(added.kind)), added.file);
        EXPECT_EQ(builds[i].target, added.file);

        const expanded::ChrPack pack = expanded::ChrPack::Parse(builds[i].build([](std::string_view) { return HamahamaSheet(kEyeSheetColours); }));
        const std::string       cfg = expanded::ToText(pack.Require("info.cfg").Payload());
        int                     keys = 0;
        for (std::size_t at = cfg.find("KEY\t"); at != std::string::npos; at = cfg.find("KEY\t", at + 1)) {
            keys++;
        }
        EXPECT_EQ(keys, expanded::kSwimHover + 1) << added.name;
        const std::string code = std::string(added.file).substr(std::string(added.file).find_last_of('/') + 1, 4);
        for (const char *part : {".mds", ".mot", ".bbp", ".wgt", ".img"}) {
            EXPECT_FALSE(pack.Require(code + part).Payload().empty()) << code << part;
        }
    }
}

// Our own sheet has a blank ball; the build puts the disc's texels there, half a turn round, and changes nothing else.
TEST(AddedFish, TheFlapFlapHasTheHamahamasEyes) {
    const auto sheet = [](const expanded::Bytes &pack, const char *img, const char *name) {
        return expanded::tim8::Read(expanded::ImgBank::Parse(expanded::ChrPack::Parse(pack).Require(img).Payload()).Block(name), true);
    };
    const auto red = [](const expanded::tim8::Picture &picture, int x, int y) {
        return static_cast<int>(picture.clut[expanded::tim8::Csm1(picture.pixels[y * picture.width + x]) * 4]);
    };
    const expanded::Bytes            own = HamahamaSheet(kEyeSheetColours);
    std::vector<expanded::DataBuild> builds = expanded::AddedFishBuilds();
    const auto                       build = std::ranges::find(builds, std::string(expanded::kFlapFlapFile), &expanded::DataBuild::target);
    ASSERT_NE(build, builds.end());
    EXPECT_EQ(build->sources, std::vector<std::string>{expanded::kHamahamaModel});
    const expanded::Bytes built = build->build([&](std::string_view) { return own; });
    const auto            eye = sheet(built, "f21a.img", "f21a"), hamahama = sheet(own, "f14a.img", "f14a");
    for (int dy : {-16, -7, 0, 13}) {
        for (int dx : {-18, 0, 5, 19}) {
            EXPECT_EQ(red(eye, 158 + dx, 201 + dy), red(hamahama, 47 - dx, 48 - dy)) << dx << " " << dy;
        }
    }
    // Built again on what it made, the same comes out; and an eye of too many colours is refused.
    EXPECT_EQ(expanded::WithHamahamaEye(built, own), built);
    EXPECT_THROW(expanded::WithHamahamaEye(built, HamahamaSheet()), std::runtime_error);
}

TEST(AddedFish, EastHarborsWaterReachesWhereACastLands) {
    EXPECT_EQ(expanded::FishingRectReach(kEastHarbor), expanded::kEastHarborReach);
    for (int spot : {0, 1, 2, 4, 5}) {
        EXPECT_EQ(expanded::FishingRectReach(spot), 0.0f) << spot;
    }
}

TEST(AddedFish, TheManboDriftsOnItsSideWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kManbo), 0.1f);
    for (int kind = 0; kind < fish::kKindCount; kind++) {
        EXPECT_EQ(expanded::FishDrifts(kind), kind == fish::kManbo) << kind;
    }
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kManbo, 30.0f), 100.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, TheOpahSwimsAtOneAndAHalfTimesThePaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kOpah), 1.5f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kOpah, 20.0f), 80.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, TheFlapFlapSwimsAtTheUsualPaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kFlapFlap), 1.0f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kFlapFlap, 14.0f), 50.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, ThePupfishSwimsAtHalfThePaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kPupfish), 0.5f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kPupfish, 5.0f), 150.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, TheIkaSwimsAtTheUsualPaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kIka), 1.0f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kIka, 14.0f), 60.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, TheTunaSwimsAtTwiceThePaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kTuna), 2.0f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kTuna, 25.0f), 100.0f / expanded::kFishPointsPerTime, 1e-4f);
}

TEST(AddedFish, TheSkeletonGarayanIsAMardanGarayanForHalfThePoints) {
    const FishInfo *bones = GetFishInfo(fish::kSkeletonGarayan), *alive = GetFishInfo(fish::kMardanGarayan);
    ASSERT_NE(bones, nullptr);
    EXPECT_EQ(bones->min_size, alive->min_size);
    EXPECT_EQ(bones->max_size, alive->max_size);
    for (float size : {alive->min_size, alive->max_size}) {
        EXPECT_EQ(FishPoints(*bones, size) * 2, FishPoints(*alive, size));
    }
    ExpectLikes(fish::kSkeletonGarayan, {
                                            {ITEM_POISONOUS_APPLE, 1.0f}
    });
    EXPECT_EQ(expanded::FishSwimPace(fish::kSkeletonGarayan), expanded::FishSwimPace(fish::kMardanGarayan));
}

// Three in twenty of the Dark Shrine's fish, the rest Nilers.
TEST(AddedFish, TheDarkShrinesFishAreNilersAndNowAndThenASkeletonGarayan) {
    int bones = 0;
    for (int roll = 0; roll < 100; roll++) {
        const int kind = expanded::SpotFish(expanded::kDarkShrineSpot, roll, -1, 20);
        EXPECT_TRUE(kind == fish::kNiler || kind == fish::kSkeletonGarayan) << roll;
        bones += kind == fish::kSkeletonGarayan ? 1 : 0;
    }
    EXPECT_EQ(bones, 15);
}

// Its fins are cut out of their sheets by their picture's alpha (the skin's a40), and it has the Mardan's swims.
TEST(AddedFish, TheSkeletonGarayansPackHasSeeThroughFinsAndTheMardansSwims) {
    std::vector<expanded::DataBuild> builds = expanded::AddedFishBuilds();
    const auto                       build = std::ranges::find(builds, std::string(expanded::kSkeletonGarayanFile), &expanded::DataBuild::target);
    ASSERT_NE(build, builds.end());
    const expanded::ChrPack pack = expanded::ChrPack::Parse(build->build([](std::string_view) { return expanded::Bytes{}; }));
    EXPECT_NE(expanded::ToText(pack.Require("f31a.mds").Payload()).find("skin__a40"), std::string::npos);
    const std::string cfg = expanded::ToText(pack.Require("info.cfg").Payload());
    int               keys = 0;
    for (std::size_t at = cfg.find("KEY\t"); at != std::string::npos; at = cfg.find("KEY\t", at + 1)) {
        keys++;
    }
    EXPECT_EQ(keys, 7 + expanded::kFishSwims);
}

TEST(AddedFish, TheMoonRaySwimsAtThreeQuartersOfThePaceWhenSummoned) {
    EXPECT_EQ(expanded::FishSwimPace(fish::kMoonRay), 0.75f);
    EXPECT_NEAR(expanded::FishSummonMultiplier(fish::kMoonRay, 16.0f), 80.0f / expanded::kFishPointsPerTime, 1e-4f);
}
