#include <cmath>
#include <functional>
#include <numbers>

#include "expanded/data/dark_shrine.hpp"
#include "expanded/data/dark_shrine_models.hpp"

namespace expanded::shrine {

namespace {

using scene::Triangle;
using scene::Vec3;

// How high the rails stand that keep a player from a drop: over the main floor, and over the landing and gallery.
constexpr double kRail = 40.0;
// The levels: the landing up the first stairs, the gallery up the second, the water in the side pools, a wall's top.
constexpr double kLanding = 50.0, kGallery = 100.0, kPool = -13.0, kWall = 80.0;
// The round floor the urn stands on, reaching over the pools.
constexpr double kRound = 241.0, kRoundReach = 200.0;

class Builder {
public:
    // The pieces f makes, and their mirror across the room's middle.
    void Both(const std::function<void()> &f) {
        const std::size_t player = ground_.player.size(), camera = ground_.camera.size();
        f();
        Mirror(ground_.player, player);
        Mirror(ground_.camera, camera);
    }

    // The pieces f makes, which only the player meets: the camera passes them.
    void PlayerOnly(const std::function<void()> &f) {
        const std::size_t camera = ground_.camera.size();
        f();
        ground_.camera.resize(camera);
    }

    void Quad(const Vec3 &a, const Vec3 &b, const Vec3 &c, const Vec3 &d) {
        for (const Triangle &triangle : {
                 Triangle{a, b, c},
                 Triangle{a, c, d}
        }) {
            ground_.player.push_back(triangle);
            ground_.camera.push_back(triangle);
        }
    }

    void Floor(double x0, double x1, double z0, double z1, double y) {
        Quad({x0, y, z0}, {x0, y, z1}, {x1, y, z1}, {x1, y, z0});
    }

    // Seen from its left, going from its first end to its second.
    void Wall(double x0, double z0, double x1, double z1, double low, double high) {
        Quad({x0, low, z0}, {x1, low, z1}, {x1, high, z1}, {x0, high, z0});
    }

    // A wall to a drop's lip, and the rail over it.
    void Drop(double x0, double z0, double x1, double z1, double low, double lip) {
        Wall(x0, z0, x1, z1, low, lip);
        PlayerOnly([&] { Wall(x0, z0, x1, z1, lip, lip + kRail); });
    }

    void Box(double x0, double x1, double z0, double z1, double low, double high) {
        Wall(x0, z1, x1, z1, low, high);
        Wall(x1, z1, x1, z0, low, high);
        Wall(x1, z0, x0, z0, low, high);
        Wall(x0, z0, x0, z1, low, high);
    }

    // A square column about a point.
    void Column(double x, double z, double half, double low, double high) { Box(x - half, x + half, z - half, z + half, low, high); }

    Ground Take() { return std::move(ground_); }

private:
    static void Mirror(std::vector<Triangle> &triangles, std::size_t from) {
        for (std::size_t i = from, end = triangles.size(); i < end; i++) {
            Triangle turned = {triangles[i][0], triangles[i][2], triangles[i][1]};
            for (Vec3 &point : turned) {
                point[0] = -point[0];
            }
            triangles.push_back(turned);
        }
    }

    Ground ground_;
};

// The right half of the main floor: the hall, the round floor and the pools' edges.
void MainFloor(Builder &b) {
    constexpr int kPieces = 12;
    auto          edge = [](int i) {
        const double angle = std::asin(kRoundReach / kRound) * (i - kPieces / 2) / (kPieces / 2);
        return std::array{kRound * std::cos(angle), kRound * std::sin(angle)};
    };
    for (int i = 0; i < kPieces; i++) {
        const auto [x0, z0] = edge(i);
        const auto [x1, z1] = edge(i + 1);
        b.Quad({0, 0, z0}, {0, 0, z1}, {x1, 0, z1}, {x0, 0, z0});
        b.Drop(x0, z0, x1, z1, kPool, 0);
    }
    const double reach = edge(0)[0];
    b.Drop(300, -kRoundReach, reach, -kRoundReach, kPool, 0);
    b.PlayerOnly([&] { b.Wall(reach, kRoundReach, 200, kRoundReach, kPool, kRail); });
    b.Wall(200, 200, 200, 800, 0, kWall);
    for (int z = 250; z < 800; z += 100) {
        b.Column(120, z, 20, 0, kWall);
    }
}

// The right-hand stairs and the landing they rise to; then the next ones and the gallery. Steps are ramps to walk on.
void Stairs(Builder &b) {
    b.Quad({150, 0, -300}, {150, 0, -250}, {285, kLanding, -250}, {285, kLanding, -300});
    b.Floor(285, 300, -300, -250, kLanding);
    b.PlayerOnly([&] { b.Wall(150, -250, 300, -250, 0, kLanding + kRail); });
    b.Drop(300, -250, 300, 200, kPool, kLanding);
    b.Drop(285, -300, 0, -300, 0, kLanding);
    b.Floor(0, 400, -400, -300, kLanding);
    b.Floor(300, 400, -300, 200, kLanding);
    for (int x : {50, 150}) {
        b.Column(x, -320, 20, kLanding, kLanding + kWall);
    }
    for (int z = -180; z <= 120; z += 100) {
        b.Column(320, z, 20, kLanding, kLanding + kWall);
    }

    b.Quad({250, kLanding, -400}, {250, kLanding, -350}, {385, kGallery, -350}, {385, kGallery, -400});
    b.Floor(385, 400, -400, -350, kGallery);
    b.PlayerOnly([&] { b.Wall(250, -350, 400, -350, kLanding, kGallery + kRail); });
    b.Drop(385, -400, 0, -400, kLanding, kGallery);
    b.Drop(400, -350, 400, 200, kLanding, kGallery);
    b.Drop(400, 200, 300, 200, kLanding, kGallery);
    b.Floor(0, 500, -500, -400, kGallery);
    b.Floor(400, 500, -400, 300, kGallery);
    b.Floor(300, 400, 200, 300, kGallery);
    b.Wall(300, 200, 300, 300, 0, kGallery + kWall);
    b.Wall(300, 300, 500, 300, kGallery, kGallery + kWall);
    b.Wall(500, 300, 500, -500, kGallery, kGallery + kWall);
    for (int x : {100, 200, 300}) {
        b.Column(x, -420, 20, kGallery, kGallery + kWall);
    }
    for (int z = -330; z <= 270; z += 100) {
        b.Column(420, z, 20, kGallery, kGallery + kWall);
    }
}

// The right half of the exit: the back wall to its mouth, its side and back, half the ramp to its clock, and a fire.
void Exit(Builder &b) {
    constexpr double kTop = kGallery + kWall, kMouth = 54.0, kBack = -577.0, kRamp = 10.0, kClock = kGallery + 8.3;
    b.Wall(500, -500, kMouth, -500, kGallery, kTop);
    b.Floor(0, kMouth, -580, -500, kGallery);
    b.Wall(kMouth, -500, kMouth, kBack, kGallery, kTop);
    b.Wall(kMouth, kBack, 0, kBack, kGallery, kTop);
    b.Quad({0, kClock, -566}, {0, kGallery, -540}, {kRamp, kGallery, -540}, {kRamp, kClock, -566});
    b.Floor(0, kRamp, kBack, -566, kClock);
    b.Wall(kRamp, kBack, kRamp, -541, kGallery, kGallery + 50);
    b.Column(40, -540, 6, kGallery, kGallery + kRail);
}

// The urn, its arms, the candle stands, and the scaffold behind it with its boards and rails.
void Urn(Builder &b) {
    constexpr int    kSides = 8;
    constexpr double kBody = 44.0, kArm = 70.0;
    auto             corner = [](int i) {
        const double angle = 2.0 * std::numbers::pi * i / kSides + std::numbers::pi / 8.0;
        return std::array{kBody * std::cos(angle), kBody * std::sin(angle)};
    };
    for (int i = 0; i < kSides; i++) {
        const auto [x0, z0] = corner(i + 1);
        const auto [x1, z1] = corner(i);
        b.Wall(x0, z0, x1, z1, 0, kShrineLiquid);
    }
    b.Both([&] {
        b.Box(41, kArm, -4, 4, 0, 90);
        b.Column(47, 47, 3, 0, 60);
        b.Column(47, -47, 3, 0, 60);
    });
    b.Box(-4, 4, 41, kArm, 0, 90);

    constexpr double kSide = 21.0, kNear = -42.5, kFar = -66.0;
    b.Box(-19, 19, kFar, -43, 0, 84);
    b.Floor(-22, 22, -67, -42, kShrineDeck);
    for (const auto &[x0, z0, x1, z1] : {
             std::array{kSide,  kFar,  -kSide, kFar },
             std::array{kSide,  kNear, kSide,  kFar },
             std::array{-kSide, kNear, kSide,  kNear},
             std::array{-kSide, kFar,  -kSide, kNear}
    }) {
        b.Wall(x0, z0, x1, z1, kShrineDeck - 2, kShrineDeck + 30);
    }
}

} // namespace

Ground SolidGround() {
    Builder b;
    b.Floor(-200, 200, 200, 800, 0);
    b.Floor(-300, 300, -300, -200, 0);
    b.Both([&] {
        MainFloor(b);
        Stairs(b);
        Exit(b);
    });
    b.Column(0, -420, 20, kGallery, kGallery + kWall);
    b.Wall(200, 800, -200, 800, 0, kWall);
    b.PlayerOnly([&] { Urn(b); });
    return b.Take();
}

} // namespace expanded::shrine
