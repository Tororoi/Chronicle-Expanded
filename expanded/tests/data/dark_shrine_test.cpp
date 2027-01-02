#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>

#include "expanded/data/dark_shrine.hpp"
#include "expanded/data/dark_shrine_models.hpp"
#include "expanded/data/fishing_spots.hpp"
#include "expanded/data/shrine_duel.hpp"
#include "expanded/data/stb.hpp"

namespace {

using expanded::Bytes;
namespace stb = expanded::stb;
namespace shrine = expanded::shrine;

constexpr std::size_t kBase = 0x58;

// A script of one label, its function's cells given.
Bytes Script(std::uint32_t label, const std::vector<std::array<std::uint32_t, 3>> &cells) {
    Bytes out(kBase, 0);
    expanded::Set32(out, stb::kCodeBaseAt, kBase);
    expanded::Set32(out, stb::kLabelCountAt, 1);
    const std::size_t header = out.size();
    out.resize(out.size() + stb::kFunctionHeader, 0);
    for (const auto &[op, a1, a2] : cells) {
        stb::AppendCell(out, op, a1, a2);
    }
    expanded::Set32(out, stb::kLabelTableAt, static_cast<std::uint32_t>(out.size()));
    expanded::Append32(out, label);
    expanded::Append32(out, static_cast<std::uint32_t>(header));
    return out;
}

// The Gallery of Time's label 100, cut to what the shrine's step finds: the floor known, then floor 25's way out.
Bytes Gallery() {
    return Script(100, {
                           {stb::kMarker,      1, 0   },
                           {stb::kLoadAddress, 3, 1   },
                           {stb::kPushConst,   1, 1   },
                           {stb::kStore,       0, 0   },
                           {stb::kPop,         0, 0   },
                           {stb::kPushConst,   1, 501 },
                           {stb::kPushConst,   1, 3   },
                           {stb::kExt,         2, 0   },
                           {stb::kCall,        0, 2500},
                           {stb::kPop,         0, 0   },
                           {stb::kPushConst,   1, 15  },
                           {stb::kPushConst,   1, 15  },
                           {stb::kPushConst,   1, 11  },
                           {stb::kAdd,         0, 0   },
                           {stb::kExt,         2, 0   },
                           {stb::kWait,        0, 0   },
                           {stb::kWait,        0, 0   },
                           {stb::kReturn,      0, 0   }
    });
}

std::array<std::uint32_t, 3> Cell(const Bytes &script, std::size_t at) {
    return {expanded::Get32(script, at), expanded::Get32(script, at + 4), expanded::Get32(script, at + 8)};
}

// The height of the highest walkable face under (x, z) no higher than from; none over a drop out of the room.
std::optional<double> GroundUnder(const std::vector<expanded::scene::Triangle> &ground, double x, double z, double from) {
    std::optional<double> best;
    for (const auto &t : ground) {
        const double ux = t[1][0] - t[0][0], uz = t[1][2] - t[0][2], vx = t[2][0] - t[0][0], vz = t[2][2] - t[0][2];
        const double det = ux * vz - vx * uz;
        if (std::abs(det) < 1e-6) {
            continue;
        }
        const double a = ((x - t[0][0]) * vz - vx * (z - t[0][2])) / det, b = (ux * (z - t[0][2]) - (x - t[0][0]) * uz) / det;
        if (a < -1e-9 || b < -1e-9 || a + b > 1 + 1e-9) {
            continue;
        }
        const double y = t[0][1] + a * (t[1][1] - t[0][1]) + b * (t[2][1] - t[0][1]);
        if (y <= from && (!best || y > *best)) {
            best = y;
        }
    }
    return best;
}

TEST(DarkShrine, FloorEighteenLeavesForTheShrine) {
    const Bytes       was = Gallery(), is = expanded::WithShrineFloor(was);
    const std::size_t known = kBase + stb::kFunctionHeader;
    const auto        jump = Cell(is, known);
    ASSERT_EQ(jump[0], stb::kJump);
    const std::size_t step = kBase + jump[1];
    EXPECT_EQ(Cell(is, step)[0], stb::kLoad);
    EXPECT_EQ(Cell(is, step + stb::kCell)[2], static_cast<std::uint32_t>(expanded::kShrineFloor));
    EXPECT_EQ(Cell(is, step + 2 * stb::kCell)[1], stb::kEqual);
    // Another floor goes to the step's last cell, which goes back to where label 100 went on.
    const auto other = Cell(is, step + 3 * stb::kCell);
    ASSERT_EQ(other[0], stb::kJumpFalse);
    const auto back = Cell(is, kBase + other[1]);
    EXPECT_EQ(back[0], stb::kJump);
    EXPECT_EQ(kBase + back[1], known + stb::kCell);
    // With the miniboss unbeaten, the floor's own room; else the way out, its map 15 and a second number, MapNo from 1.
    EXPECT_EQ(Cell(is, step + 4 * stb::kCell)[2], expanded::kShrineBeatenCommand);
    const auto beaten = Cell(is, step + 8 * stb::kCell);
    ASSERT_EQ(beaten[0], stb::kJumpTrue);
    EXPECT_EQ(Cell(is, step + 9 * stb::kCell)[0], stb::kCall);
    EXPECT_NE(expanded::ToText(is).find(expanded::kShrineFloorMap), std::string::npos);
    const std::size_t out = kBase + beaten[1];
    EXPECT_EQ(Cell(is, out + 6 * stb::kCell)[2] + Cell(is, out + 7 * stb::kCell)[2], static_cast<std::uint32_t>(expanded::kShrineMap + 1));
    // Floor 25's own is as it was.
    EXPECT_TRUE(std::equal(was.begin() + static_cast<std::ptrdiff_t>(known + stb::kCell), was.end(), is.begin() + static_cast<std::ptrdiff_t>(known + stb::kCell)));
}

TEST(DarkShrine, TheHordeBeatenLeavesForTheShrine) {
    const Bytes script = expanded::WithShrineFloor(Gallery());
    const auto  won = stb::Label(script, static_cast<std::uint32_t>(expanded::kShrineWonLabel));
    ASSERT_TRUE(won.has_value());
    bool marked = false, left = false;
    for (std::size_t at = *won + stb::kFunctionHeader; at + stb::kCell <= script.size() && Cell(script, at)[0] != stb::kReturn; at += stb::kCell) {
        const auto cell = Cell(script, at);
        marked = marked || (cell[0] == stb::kPushConst && cell[2] == expanded::kShrineWonCommand);
        left = left || (cell[0] == stb::kPushConst && cell[2] == static_cast<std::uint32_t>(expanded::kShrineMap + 1));
    }
    EXPECT_TRUE(marked);
    EXPECT_TRUE(left);
}

TEST(DarkShrine, TheLeadersDuelComesBeforeTheHorde) {
    const Bytes       script = expanded::WithShrineFloor(Gallery());
    const std::string text = expanded::ToText(script);
    for (const char *file : {expanded::kDuelPack, "leader.cfg", "dancer.cfg", "crowd.cfg", "ebat.img"}) {
        EXPECT_NE(text.find(file), std::string::npos) << file;
    }
}

TEST(DarkShrine, AnotherScriptIsRefused) {
    EXPECT_ANY_THROW(expanded::WithShrineFloor(Script(100, {
                                                               {stb::kReturn, 0, 0}
    })));
}

TEST(DarkShrine, ItsScriptHasEveryLabelItsEventsRun) {
    const Bytes script = expanded::ShrineScript(Gallery());
    for (int label : {128, expanded::kShrineSignLabel, expanded::kShrineExitLabel, expanded::kShrineChestLabel, 133, 134}) {
        EXPECT_TRUE(stb::Label(script, static_cast<std::uint32_t>(label)).has_value()) << label;
    }
    EXPECT_FALSE(stb::Label(script, 100).has_value());
}

TEST(DarkShrine, TheWayFromTheDoorToTheClockIsSolid) {
    const auto ground = shrine::SolidGround().player;
    double     height = 0.0;
    // The hall, round the urn, both right-hand stairs, along the gallery behind its columns, into the exit, up its ramp.
    const std::array<std::array<double, 2>, 10> way = {
        {{0, 700}, {0, 150}, {120, 0}, {100, -220}, {145, -275}, {295, -275}, {295, -325}, {245, -375}, {392, -375}, {392, -470}}
    };
    auto walk = [&](const std::array<double, 2> &from, const std::array<double, 2> &to) {
        const double length = std::hypot(to[0] - from[0], to[1] - from[1]);
        for (double d = 0; d <= length; d += 1.0) {
            const double                x = from[0] + (to[0] - from[0]) * d / length, z = from[1] + (to[1] - from[1]) * d / length;
            const std::optional<double> under = GroundUnder(ground, x, z, height + 2.0);
            ASSERT_TRUE(under.has_value()) << x << ", " << z;
            ASSERT_LT(std::abs(*under - height), 2.0) << x << ", " << z;
            height = *under;
        }
    };
    for (std::size_t i = 0; i + 1 < way.size(); i++) {
        walk(way[i], way[i + 1]);
    }
    EXPECT_NEAR(height, 100.0, 0.01);
    walk({392, -470}, {0, -470});
    walk({0, -470}, {0, -570});
    EXPECT_NEAR(height, 108.3, 0.01);
}

TEST(DarkShrine, TheFishingStandIsOnTheScaffoldOverThePool) {
    const expanded::FishingSpot *spot = expanded::FishingSpotOfMap(expanded::kShrineMap);
    ASSERT_NE(spot, nullptr);
    EXPECT_TRUE(spot->own_town);
    const auto under = GroundUnder(shrine::SolidGround().player, spot->stance[0], spot->stance[2], spot->stance[1] + 1.0);
    ASSERT_TRUE(under.has_value());
    EXPECT_NEAR(*under, spot->stance[1], 0.01);
    EXPECT_GT(std::hypot(spot->stance[0], spot->stance[2]), spot->pool);
    for (const expanded::DataBuild &build : expanded::FishingSpotBuilds()) {
        EXPECT_EQ(build.target.find(expanded::kShrineCode), std::string::npos) << build.target;
    }
}

// At the clock the game's own window of the next floor or the way out opens, then the party goes to one or the other.
TEST(DarkShrine, TheClockLeadsToTheNextFloorOrTheWayOut) {
    const Bytes       script = expanded::ShrineScript(Gallery());
    const std::size_t header = *stb::Label(script, expanded::kShrineExitLabel);
    int               windows = 0, next = 0, out = 0;
    for (std::size_t at = header + stb::kFunctionHeader; at + stb::kCell <= script.size(); at += stb::kCell) {
        const auto cell = Cell(script, at);
        if (cell[0] != stb::kPushConst) {
            continue;
        }
        windows += cell[2] == 1070 ? 1 : 0;
        next += cell[2] == static_cast<std::uint32_t>(expanded::kGalleryOfTimeJump) ? 1 : 0;
        out += cell[2] == static_cast<std::uint32_t>(expanded::kCastleEntrance + 1) ? 1 : 0;
    }
    EXPECT_EQ(windows, 1);
    EXPECT_EQ(next, 1);
    EXPECT_EQ(out, 1);
}

} // namespace
