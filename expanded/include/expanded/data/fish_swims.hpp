#pragma once

// The caught fish's swims: each kind's angling model (chara/fNNa.chr) copied to a pack of its own with three looping
// motions of a real fish's swimming added after the disc's, built at extraction. The disc's packs, which the angling
// plays, are left as they are. Includes no game header, so dcdata can build with it.

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "expanded/data/bytes.hpp"
#include "expanded/data/data_build.hpp"
#include "expanded/data/rig_math.hpp"

namespace expanded {

// The motions' KEYs, after the disc's seven (0 to 6).
enum FishSwim : int {
    kSwimCruise = 7, // at ease
    kSwimChase = 8,  // after something
    kSwimHover = 9,  // in place
};

inline constexpr int kFishSwims = 3;

// The built pack of an angling model's, by its disc path (GetFishFileName).
std::string FishSwimFile(std::string_view disc_path);

namespace fish_swim {

// A value over a loop: mean + amp sin(2 pi (cycles t + phase)), t from 0 to 1 (cycles whole, so it loops).
struct Wave {
    double mean = 0, amp = 0, cycles = 0, phase = 0;

    double At(double t) const;
};

// A joint chain moved as the disc's motion key moves it, repeats times over the loop.
struct Original {
    int key = -1;
    int repeats = 0;

    explicit operator bool() const { return key >= 0; }
};

// A blade with a wave of its own (Piccoly's leaf): each joint stands as motion key holds it on average, swung to the
// sides by a wave of waves lengths down the blade passing cycles times a loop, root to tip degrees wide, nodding nod.
struct Ribbon {
    int    key = -1;
    double cycles = 0, waves = 0, root = 0, tip = 0, nod = 0;

    explicit operator bool() const { return key >= 0; }
};

// How a fin moves, degrees about its shoulder in the bind pose, carried by the body. A paired fin: sweep (+ back along
// the flank), lift (+ down) and twist (about its own length; 90 makes the blade a wing), the right side alt of a cycle
// after the left. One on the midline: wag to the sides and rake (+ back). Each joint after the first swings tip of the
// stroke, lag of a cycle later, and bends curl.
struct Stroke {
    Wave     sweep, lift, twist, wag, rake;
    double   alt = 0, lag = 0.08, tip = 0.35, curl = 0;
    Original original;
    Ribbon   ribbon;
};

// One loop. The midline is a travelling wave, x(s, t) = L a(s) sin(2 pi (beats t - s / wave + phase)), s from the nose (0)
// to the tail's tip (1), its half-width a(s) the polynomial envelope, in body lengths; the tail fin turns tail times as
// far as the wave does there.
struct Gait {
    double                seconds = 0;
    int                   frames = 0;
    double                beats = 1;
    std::array<double, 4> envelope{};
    double                wave = 1, tail = 1, phase = 0;
    Wave                  burst;            // added to the wave's width, 0 leaving it
    Wave                  pitch, roll, bob; // the body's: degrees (+ nose up), and units up
    Wave                  jaw;              // degrees open, unless jaw_original
    Original              jaw_original;
    std::vector<Stroke>   fins;         // in the rig's order
    std::vector<Wave>     twist;        // each spine joint's own roll (Negie's screw); none for no roll
    Wave                  stretch{1.0}; // Negie's thread, times its length
    Wave                  crest;        // the rig's crest joint's pitch
};

using Chain = std::vector<int>;

// A fish's joints, by the number in their names (jnt<n>_1): the spine from the nose to the tail fin, the jaw, the fins
// (a paired one's left and right, a midline one's own chain) and a crest that nods (Bon's; 0 for none).
struct Rig {
    const char                     *code; // the pack's name
    Chain                           spine;
    int                             jaw;
    std::vector<std::vector<Chain>> fins;
    int                             crest = 0;
    std::array<Gait, kFishSwims>    gaits; // cruise, chase, hover
};

// Every fish's (fish_gaits.cpp).
const std::vector<Rig> &Rigs();

// A skin weight the disc's pack lacks: Bon's and Negie's skins are keyed vertex by vertex, so theirs were solved from
// those keys (fish_weights.cpp). Bone is a frame's index, percent its share of the vertex.
struct Weight {
    short vertex, bone;
    float percent;
};

std::span<const Weight> SolvedWeights(std::string_view code);

} // namespace fish_swim

// A fish's pack with its swims, from the disc's.
Bytes BuildFishSwims(const fish_swim::Rig &rig, std::span<const unsigned char> pack);

std::vector<DataBuild> FishSwimBuilds();

} // namespace expanded
