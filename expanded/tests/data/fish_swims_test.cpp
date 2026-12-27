#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "expanded/data/chr_pack.hpp"
#include "expanded/data/data_build.hpp"
#include "expanded/data/fish_swims.hpp"
#include "expanded/data/gemron_parts.hpp"

using namespace expanded;
using fish_swim::Gait;
using fish_swim::Rig;
using fish_swim::Rigs;
using fish_swim::Wave;

namespace {

bool Whole(double x) {
    return std::fabs(x - std::nearbyint(x)) < 1e-9;
}

// The frames of a cfg's KEY lines.
std::vector<std::pair<int, int>> Keys(const ChrPack &pack) {
    const std::string                text = ToText(pack.Require("info.cfg").Payload());
    std::vector<std::pair<int, int>> keys;
    for (std::size_t at = text.find("KEY\t"); at != std::string::npos; at = text.find("KEY\t", at + 1)) {
        int first = 0, last = 0;
        std::sscanf(text.c_str() + at + 4, "%d, %d", &first, &last);
        keys.emplace_back(first, last);
    }
    return keys;
}

} // namespace

TEST(FishSwims, AFishsPackIsItsOwn) {
    EXPECT_EQ(FishSwimFile("chara/f03a.chr"), "expanded/fish/f03a.chr");
}

TEST(FishSwims, NoneIsBuiltOverADiscFile) {
    for (const DataBuild &build : FishSwimBuilds()) {
        EXPECT_TRUE(build.target.starts_with("expanded/fish/")) << build.target;
        EXPECT_FALSE(build.target.starts_with(kRebuiltDiscFolder)) << build.target;
    }
}

TEST(FishSwims, EveryWaveComesRoundOnceALoop) {
    EXPECT_EQ(Rigs().size(), 17u);
    for (const Rig &rig : Rigs()) {
        for (const Gait &gait : rig.gaits) {
            std::vector<Wave> waves = {gait.burst, gait.pitch, gait.roll, gait.bob, gait.jaw, gait.stretch, gait.crest};
            waves.insert(waves.end(), gait.twist.begin(), gait.twist.end());
            for (const fish_swim::Stroke &fin : gait.fins) {
                waves.insert(waves.end(), {fin.sweep, fin.lift, fin.twist, fin.wag, fin.rake});
                EXPECT_TRUE(Whole(fin.ribbon.cycles)) << rig.code;
            }
            for (const Wave &wave : waves) {
                EXPECT_TRUE(Whole(wave.cycles)) << rig.code;
            }
            EXPECT_TRUE(Whole(gait.beats)) << rig.code;
            EXPECT_EQ(gait.fins.size(), rig.fins.size()) << rig.code;
            EXPECT_TRUE(gait.twist.empty() || gait.twist.size() == rig.spine.size()) << rig.code;
        }
    }
}

TEST(FishSwims, TheSolvedWeightsMakeWholeVertices) {
    for (const char *code : {"f13a", "f15a"}) {
        std::vector<double> sum;
        for (const fish_swim::Weight &weight : fish_swim::SolvedWeights(code)) {
            sum.resize(std::max(sum.size(), std::size_t(weight.vertex) + 1));
            sum[std::size_t(weight.vertex)] += weight.percent;
        }
        EXPECT_FALSE(sum.empty());
        for (double percent : sum) {
            EXPECT_NEAR(percent, 100.0, 0.05) << code;
        }
    }
    EXPECT_TRUE(fish_swim::SolvedWeights("f03a").empty());
}

// DC_TEST_DATA: every fish built from the disc's pack: the disc's own motions kept (all but the baked vertices of the two
// fish that get weights), each swim ending as it began, every track keyed over all three.
TEST(FishSwims, KeepTheDiscsMotionsAndLoop) {
    const char *data = std::getenv("DC_TEST_DATA");
    if (data == nullptr) {
        GTEST_SKIP() << "DC_TEST_DATA is not set";
    }
    for (const Rig &rig : Rigs()) {
        const std::string code = rig.code;
        const Bytes       disc = ReadDataFile(std::filesystem::path(data) / "chara" / (code + ".chr"));
        const ChrPack     from = ChrPack::Parse(disc), built = ChrPack::Parse(BuildFishSwims(rig, disc));
        const auto        keys = Keys(built);
        ASSERT_EQ(keys.size(), std::size_t(kSwimHover) + 1) << code;
        const auto disc_keys = Keys(from);
        EXPECT_TRUE(std::equal(disc_keys.begin(), disc_keys.end(), keys.begin())) << code;

        // Weights need a bind pose to weigh from: the engine inverts it, and an empty one draws no skin.
        const Bytes bind = built.Require(code + ".bbp").Payload();
        for (const MotTrack &bone : MotFile::FromRecord(built.Require(code + ".wgt")).tracks) {
            EXPECT_EQ(GetF32(bind, bone.w1 * bbp::kEntry + 60), 1.0f) << code << " frame " << bone.w1;
        }

        const MotFile old = MotFile::FromRecord(from.Require(code + ".mot"));
        MotFile       now = MotFile::FromRecord(built.Require(code + ".mot"));
        for (const MotTrack &track : old.tracks) {
            if (track.w2 == mot::kVertex) {
                continue;
            }
            const MotTrack *same = now.TrackBy(track.w0, track.w2);
            ASSERT_NE(same, nullptr) << code;
            ASSERT_GT(same->keys.size(), track.keys.size()) << code;
            for (std::size_t k = 0; k < track.keys.size(); k++) {
                EXPECT_EQ(same->keys[k].raw, track.keys[k].raw) << code;
            }
        }
        for (const MotTrack &track : now.tracks) {
            for (int swim : {kSwimCruise, kSwimChase, kSwimHover}) {
                const auto [first, last] = keys[std::size_t(swim)];
                std::set<int> frames;
                for (const MotKeyframe &key : track.keys) {
                    frames.insert(int(key.Frame()));
                }
                EXPECT_TRUE(frames.contains(first) && frames.contains(last)) << code;
                const Vec4   a = TrackAt(track, first), b = TrackAt(track, last);
                const double side = track.w2 == mot::kRotation && Dot(a, b) < 0 ? -1.0 : 1.0;
                for (std::size_t c = 0; c < 4; c++) {
                    EXPECT_NEAR(a[c], side * b[c], 1e-5) << code;
                }
            }
        }
    }
}
