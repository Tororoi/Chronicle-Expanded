#include "expanded/data/shrine_duel.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <functional>
#include <map>
#include <numbers>
#include <optional>
#include <string_view>
#include <utility>

#include "expanded/data/chr_pack.hpp"
#include "expanded/data/dark_shrine.hpp"
#include "expanded/data/gemron_parts.hpp"
#include "expanded/data/model_parts.hpp"
#include "expanded/data/rig_math.hpp"
#include "expanded/data/town_script.hpp"

namespace expanded {

namespace {

using namespace town_script;

constexpr double kPi = std::numbers::pi;

// The fight's turn in the room: it runs along -x, here toward the urn.
constexpr double kDuelYaw = -kPi / 2;
// The fight's motions: first and last frame, and the frames a step.
constexpr std::array<std::tuple<int, int, double>, 5> kFight = {
    {{10, 30, 0.2}, {31, 43, 0.2}, {46, 51, 0.2}, {52, 83, 0.2}, {84, 128, 0.2}}
};
constexpr int kFightFrom = 10, kFightTo = 128;

// The dance's end: the opening's last (01p19a5, 01p17a5), from these frames of the leader's and a dancer's, kept every
// kDanceStep frames, as two motions after the fight's, one a shot.
constexpr int kDanceAt = 1000, kDanceFrames = 276, kFirstShot = 118, kDanceStep = 3;
constexpr int kLeaderDance = 472, kDancerDance = 501;

// Where the opening has the leader before the genie, and what each shot of the dance sees: the camera's place at its start
// and end, and what it looks at.
constexpr float kLeaderZ = 108.8f;

struct Shot {
    int  from, to;
    Vec3 start, end, look;
};

constexpr std::array<Shot, 2> kShots = {
    {{kDanceAt, kDanceAt + kFirstShot, {24, 26, 490}, {16, 19, 462}, {0, 12, 150}},
     {kDanceAt + kFirstShot + 1, kDanceAt + kDanceFrames, {-20, 10, 62}, {-9, 13, 80}, {0, 13, 109}}}
};
constexpr double kShotFov = 41.0;

// ---- The fight's turns taken by another skeleton.

enum Joint {
    kHip,
    kSpine,
    kNeck,
    kFace,
    kArmL,
    kForearmL,
    kHandL,
    kArmR,
    kForearmR,
    kHandR,
    kThighL,
    kShinL,
    kFootL,
    kToeL,
    kThighR,
    kShinR,
    kFootR,
    kToeR,
    kJoints
};

using Names = std::array<const char *, kJoints>;

constexpr Names kWolf = {"hip", "spine", "neck", "face", "l_arm", "l_farm", "l_hand", "r_arm", "r_farm",
                         "r_hand", "l_upleg", "l_leg", "l_foot", "l_toe", "r_upleg", "r_leg", "r_foot", "r_toe"};
constexpr Names kDancer = {"hip", "spine", "neck", "face", "l_arm", "l_farm", "l_hand", "r_arm", "r_farm",
                           "r_hand", "l_upleg", "l_leg", "l_foot", nullptr, "r_upleg", "r_leg", "r_foot", nullptr};
constexpr Names kLeader = {"jnt1_1", "jnt2_1", "jnt3_1", "jnt4_1", "jnt33_1", "jnt33_2", "jnt34_1", "jnt27_1", "jnt27_2",
                           "jnt28_1", "jnt14_1", "jnt14_2", "jnt15_1", "jnt16_1", "jnt20_1", "jnt20_2", "jnt21_1", "jnt22_1"};

// A limb's joint and the one it points at.
constexpr std::array<std::pair<Joint, Joint>, 10> kLimbs = {
    {{kArmL, kForearmL},
     {kForearmL, kHandL},
     {kArmR, kForearmR},
     {kForearmR, kHandR},
     {kThighL, kShinL},
     {kShinL, kFootL},
     {kThighR, kShinR},
     {kShinR, kFootR},
     {kFootL, kToeL},
     {kFootR, kToeR}}
};

Vec3 Minus(const Vec3 &a, const Vec3 &b) {
    return Add(a, Scale(b, -1.0));
}

// Row vectors throughout: a point's world place is its own times its joint's turn.
Vec3 Turned(const Vec3 &v, const Mat3 &m) {
    return VecMatExact(v, m);
}

// The least turn taking direction a to b.
Mat3 Between(const Vec3 &from, const Vec3 &to) {
    const Vec3   a = Unit(from), b = Unit(to);
    const double c = Dot(a, b);
    if (c < -0.9999) {
        const Vec3 x = Unit(Cross(a, std::abs(a[0]) < 0.9 ? Vec3{1, 0, 0} : Vec3{0, 1, 0}));
        Mat3       half{};
        for (std::size_t i = 0; i < 3; i++) {
            for (std::size_t j = 0; j < 3; j++) {
                half[i][j] = 2 * x[i] * x[j] - (i == j ? 1.0 : 0.0);
            }
        }
        return half;
    }
    const Vec3 v = Cross(a, b);
    const Mat3 k = {
        {{0, v[2], -v[1]}, {-v[2], 0, v[0]}, {v[1], -v[0], 0}}
    };
    const Mat3 kk = MatMul(k, k);
    Mat3       turn{};
    for (std::size_t i = 0; i < 3; i++) {
        for (std::size_t j = 0; j < 3; j++) {
            turn[i][j] = (i == j ? 1.0 : 0.0) + k[i][j] + kk[i][j] / (1 + c);
        }
    }
    return turn;
}

// The axes of a trunk that points along up, its left side along left.
Mat3 Axes(const Vec3 &up, const Vec3 &left) {
    const Vec3 u = Unit(up), f = Unit(Cross(left, u));
    return {Cross(u, f), u, f};
}

struct Posed {
    std::vector<Mat3> turn;
    std::vector<Vec3> at;
};

// A skeleton, and its motion if it has one.
struct Rig {
    std::vector<MdsFrame>                                               frames;
    MotFile                                                             mot;
    std::map<std::pair<std::uint32_t, std::uint32_t>, const MotTrack *> tracks;
    std::array<int, kJoints>                                            joint{};

    Rig(const Bytes &model, const Names &names, const ChrRecord *motion = nullptr) : frames(ReadMdsSkeleton(model)) {
        for (std::size_t j = 0; j < kJoints; j++) {
            const MdsFrame *frame = names[j] == nullptr ? nullptr : FindFrame(frames, names[j]);
            if (names[j] != nullptr && frame == nullptr) {
                Bad(std::format("no joint {}", names[j]));
            }
            joint[j] = frame == nullptr ? -1 : frame->index;
        }
        if (motion != nullptr) {
            mot = MotFile::FromRecord(*motion);
            for (const MotTrack &track : mot.tracks) {
                if (!track.keys.empty()) {
                    tracks[{track.w0, track.w2}] = &track;
                }
            }
        }
    }

    Rig(const Rig &) = delete;
    Rig &operator=(const Rig &) = delete;

    // Its pose at a frame, or at rest.
    Posed At(std::optional<double> frame) const {
        Posed pose;
        for (const MdsFrame &f : frames) {
            Mat3 turn = RotOf(f.local);
            Vec3 at = TransOf(f.local);
            if (frame) {
                if (auto found = tracks.find({static_cast<std::uint32_t>(f.index), mot::kRotation}); found != tracks.end()) {
                    turn = QuatToMat(TrackAt(*found->second, *frame));
                }
                if (auto found = tracks.find({static_cast<std::uint32_t>(f.index), mot::kTranslation}); found != tracks.end()) {
                    const Vec4 t = TrackAt(*found->second, *frame);
                    at = {t[0], t[1], t[2]};
                }
            }
            if (f.parent >= 0) {
                const auto p = static_cast<std::size_t>(f.parent);
                at = Add(Turned(at, pose.turn[p]), pose.at[p]);
                turn = MatMul(turn, pose.turn[p]);
            }
            pose.turn.push_back(turn);
            pose.at.push_back(at);
        }
        return pose;
    }
};

// The joints a grounded body may rest on.
double Lowest(const Posed &pose, const std::array<int, kJoints> &joint) {
    double low = 1e9;
    for (Joint j : {kFootL, kFootR, kToeL, kToeR, kHandL, kHandR, kHip, kNeck, kForearmL, kForearmR}) {
        if (joint[j] >= 0) {
            low = std::min(low, pose.at[static_cast<std::size_t>(joint[j])][1]);
        }
    }
    return low;
}

// The fight's turns of source on to, as its tracks: each trunk joint set as the source's trunk is, each limb turned as the
// source's turns and laid along it. hung is the joint its place goes on, and sole how much higher its lowest joint stands
// over the ground than the source's. hips, when given, takes its hips' turn from rest and place each frame.
struct Hips {
    Mat3 turn;
    Vec3 at;
};

std::vector<MotTrack> Retargeted(const Rig &source, const Rig &to, int hung, double sole, std::vector<Hips> *hips = nullptr) {
    const Posed rest = source.At(std::nullopt), own = to.At(std::nullopt);
    const auto &a = source.joint, &b = to.joint;
    auto        place = [](const Posed &pose, const std::array<int, kJoints> &joint, Joint j) { return pose.at[static_cast<std::size_t>(joint[j])]; };
    auto        turn = [](const Posed &pose, const std::array<int, kJoints> &joint, Joint j) { return pose.turn[static_cast<std::size_t>(joint[j])]; };
    auto        trunk = [&](const Posed &pose, const std::array<int, kJoints> &joint, Joint at, Joint up, Joint left, Joint right) {
        return Axes(Minus(place(pose, joint, up), place(pose, joint, at)), Minus(place(pose, joint, left), place(pose, joint, right)));
    };

    std::map<int, MotTrack> turns;
    MotTrack                places{.w0 = static_cast<std::uint32_t>(hung), .w2 = mot::kTranslation, .w6 = MotTrack::kTagW6, .w7 = MotTrack::kTagW7, .keys = {}};
    std::map<int, Vec4>     last;
    for (int frame = kFightFrom; frame <= kFightTo; frame++) {
        const Posed         now = source.At(frame);
        std::map<int, Mat3> want;
        auto                set = [&](Joint j, const Mat3 &turned) { want[b[j]] = MatMul(turn(own, b, j), turned); };
        auto                moved = [&](Joint j) { return MatMul(Transpose(turn(rest, a, j)), turn(now, a, j)); };
        set(kHip, MatMul(Transpose(trunk(own, b, kHip, kSpine, kThighL, kThighR)), trunk(now, a, kHip, kSpine, kThighL, kThighR)));
        set(kSpine, MatMul(Transpose(trunk(own, b, kSpine, kNeck, kArmL, kArmR)), trunk(now, a, kSpine, kNeck, kArmL, kArmR)));
        set(kNeck, moved(kNeck));
        set(kFace, moved(kFace));
        for (const auto &[j, tip] : kLimbs) {
            if (b[j] < 0) {
                continue;
            }
            if (b[tip] < 0) {
                set(j, moved(j));
                continue;
            }
            const Vec3 along = Minus(place(own, b, tip), place(own, b, j));
            const Mat3 turned = MatMul(Between(along, Minus(place(rest, a, tip), place(rest, a, j))), moved(j));
            set(j, MatMul(turned, Between(Turned(along, turned), Minus(place(now, a, tip), place(now, a, j)))));
        }
        for (const auto &[hand, forearm] : {
                 std::pair{kHandL, kForearmL},
                 std::pair{kHandR, kForearmR}
        }) {
            // With its forearm, bent at the wrist as the source's is.
            const Mat3 arm = MatMul(Transpose(turn(own, b, forearm)), want[b[forearm]]);
            set(hand, MatMul(arm, MatMul(Transpose(moved(forearm)), moved(hand))));
        }

        Posed pose;
        for (std::size_t i = 0; i < to.frames.size(); i++) {
            const MdsFrame &f = to.frames[i];
            const bool      root = f.parent < 0;
            const Mat3      above = root ? kIdentity : pose.turn[static_cast<std::size_t>(f.parent)];
            Mat3            local = RotOf(f.local);
            if (auto found = want.find(f.index); found != want.end()) {
                local = MatMul(found->second, Transpose(above));
                Vec4 q = MatToQuat(local);
                if (auto before = last.find(f.index); before != last.end() && Dot(q, before->second) < 0) {
                    q = {-q[0], -q[1], -q[2], -q[3]};
                }
                last[f.index] = q;
                MotTrack &track = turns[f.index];
                track.w0 = static_cast<std::uint32_t>(f.index);
                track.w6 = MotTrack::kTagW6;
                track.w7 = MotTrack::kTagW7;
                track.keys.push_back(MotKeyframe::Make(static_cast<std::uint32_t>(frame), q));
            }
            pose.turn.push_back(MatMul(local, above));
            pose.at.push_back(root ? TransOf(f.local) : Add(Turned(TransOf(f.local), above), pose.at[static_cast<std::size_t>(f.parent)]));
        }
        // Its hips over the source's, as high as puts it on the ground when the source is.
        Vec3 shift = Minus(place(now, a, kHip), place(pose, b, kHip));
        shift[1] = Lowest(now, a) + sole - Lowest(pose, b);
        if (hips != nullptr) {
            hips->push_back({MatMul(Transpose(turn(own, b, kHip)), turn(pose, b, kHip)), Add(place(pose, b, kHip), shift)});
        }
        const Vec3 at = Add(TransOf(to.frames[static_cast<std::size_t>(hung)].local), shift);
        places.keys.push_back(MotKeyframe::Make(static_cast<std::uint32_t>(frame), {at[0], at[1], at[2], 0.0}));
    }
    std::vector<MotTrack> tracks;
    for (auto &[joint, track] : turns) {
        tracks.push_back(std::move(track));
    }
    tracks.push_back(std::move(places));
    std::ranges::stable_sort(tracks, {}, &MotTrack::w0);
    return tracks;
}

// A dance's tracks from frame from on, moved to kDanceAt, put with the fight's of the same joint and channel.
void AddDance(std::vector<MotTrack> &tracks, const Rig &rig, int from) {
    for (const auto &[key, track] : rig.tracks) {
        if (key.second != mot::kRotation && key.second != mot::kTranslation) {
            continue;
        }
        auto into = std::ranges::find_if(tracks, [&](const MotTrack &t) { return t.w0 == key.first && t.w2 == key.second; });
        if (into == tracks.end()) {
            MotTrack made{.w0 = key.first, .w2 = key.second, .w6 = MotTrack::kTagW6, .w7 = MotTrack::kTagW7, .keys = {}};
            // Out of the dance, at rest.
            if (key.second == mot::kTranslation) {
                const Vec3 rest = TransOf(rig.frames[key.first].local);
                made.keys = {MotKeyframe::Make(kFightFrom, {rest[0], rest[1], rest[2], 0.0}), MotKeyframe::Make(kFightTo, {rest[0], rest[1], rest[2], 0.0})};
            } else {
                const Vec4 rest = MatToQuat(RotOf(rig.frames[key.first].local));
                made.keys = {MotKeyframe::Make(kFightFrom, rest), MotKeyframe::Make(kFightTo, rest)};
            }
            tracks.push_back(std::move(made));
            into = std::prev(tracks.end());
        }
        for (int f = 0; f <= kDanceFrames; f += kDanceStep) {
            into->keys.push_back(MotKeyframe::Make(static_cast<std::uint32_t>(kDanceAt + f), TrackAt(*track, from + f)));
        }
    }
    std::ranges::stable_sort(tracks, {}, &MotTrack::w0);
}

// Her loincloth, whose every vertex has a track of its own: hung from her hips in the fight, as the dance has it there.
void AddCloth(std::vector<MotTrack> &tracks, const Rig &rig, const Bytes &model, const std::vector<Hips> &hips) {
    const MdsFrame *cloth = FindFrame(rig.frames, "maekake");
    const MdtMesh   mesh = MdtMesh::Parse(MdtAt(model, static_cast<std::size_t>(cloth->mesh)));
    const Vec3      rest = rig.At(std::nullopt).at[static_cast<std::size_t>(rig.joint[kHip])];
    for (const MotTrack &dance : rig.mot.tracks) {
        if (dance.w0 != static_cast<std::uint32_t>(cloth->index) || dance.w2 != mot::kVertex || dance.keys.empty()) {
            continue;
        }
        const std::array<double, 4> own = mesh.positions.at(dance.w1 - 1);
        const Vec3                  hung = Minus({own[0], own[1], own[2]}, rest);
        MotTrack                    track = dance;
        track.keys.clear();
        for (std::size_t i = 0; i < hips.size(); i++) {
            const Vec3 at = Add(Turned(hung, hips[i].turn), hips[i].at);
            track.keys.push_back(MotKeyframe::Make(static_cast<std::uint32_t>(kFightFrom + static_cast<int>(i)), {at[0], at[1], at[2], 0.0}));
        }
        for (int f = 0; f <= kDanceFrames; f += kDanceStep) {
            track.keys.push_back(MotKeyframe::Make(static_cast<std::uint32_t>(kDanceAt + f), TrackAt(dance, kLeaderDance + f)));
        }
        tracks.push_back(std::move(track));
    }
}

// The fight's camera and the dance's two shots', as she has them: the game takes a camera from where its character stands.
void AddCamera(std::vector<MotTrack> &tracks, const Rig &source) {
    for (std::uint32_t channel : {mot::kCameraPosition, mot::kCameraReference, mot::kCameraFov}) {
        const auto found = source.tracks.find({0u, channel});
        if (found == source.tracks.end()) {
            Bad("the fight has no camera");
        }
        MotTrack track = *found->second;
        for (const Shot &shot : kShots) {
            for (auto [frame, at] : {
                     std::pair{shot.from, shot.start},
                     std::pair{shot.to,   shot.end  }
            }) {
                // She dances turned half round, at kLeaderZ.
                const Vec3 seen = channel == mot::kCameraPosition ? at : shot.look;
                const Vec3 v = channel == mot::kCameraFov ? Vec3{kShotFov, 0, 0} : Vec3{-seen[0], seen[1], kLeaderZ - seen[2]};
                track.keys.push_back(MotKeyframe::Make(static_cast<std::uint32_t>(frame), {v[0], v[1], v[2], 0.0}));
            }
        }
        tracks.push_back(std::move(track));
    }
}

ChrRecord Motion(std::string_view name, std::vector<MotTrack> tracks) {
    return ChrRecord::Make(name, MotFile{.tracks = std::move(tracks)}.BuildPayload());
}

// A character's settings: its picture, model and motion (with the file of its bind and weights, if it is skinned, and the
// meshes that bend with it), and the fight's and the dance's motions it has.
ChrRecord Settings(std::string_view name, std::string_view picture, std::string_view model, std::string_view skin,
                   std::initializer_list<std::string_view> skinned, bool fights, bool dances) {
    std::string text = std::format("IMG 0,\"{}\"\r\nIMG_END\r\n\r\nMATERIAL_ANIME 0\r\nVERTEX_ANIME {}\r\nSHADOW_VERTEX_ANIME 0\r\n", picture, skin.empty() ? 0 : 1);
    for (std::string_view mesh : skinned) {
        text += std::format("ALLOC_DBUFF \"{}\"\r\n", mesh);
    }
    text += std::format("MODEL \"{}.mds\"\r\nBODY_SIZE 17,7,60\r\n", model);
    text += skin.empty() ? std::format("MOTION 0, \"{}.mot\", \"\", \"\"\r\n", name) : std::format("MOTION 0, \"{}.mot\", \"{}.bbp\", \"{}.wgt\"\r\n", name, skin, skin);
    text += "KEY_START 0\r\n";
    if (fights) {
        for (const auto &[from, to, speed] : kFight) {
            text += std::format("KEY {}, {}, {}\r\n", from, to, speed);
        }
    }
    if (dances) {
        for (const Shot &shot : kShots) {
            text += std::format("KEY {}, {}, 0.5\r\n", shot.from, shot.to);
        }
    }
    text += "MOTION_END\r\n";
    return ChrRecord::Make(std::format("{}.cfg", name), ToBytes(text));
}

// ---- The scene.

// Its characters, and each one's motions: the fight's five and then the dance's two, or the dance's alone.
constexpr int kLeaderNpc = 0, kDancerNpc = 1, kCrowdNpc = 2, kPlayer = -1;
constexpr int kFightMotions = static_cast<int>(kFight.size());
// The disc's motions of Toan's for the fight start here.
constexpr int kToanFight = 300;
// A motion command's ways: cut to it, and hold its last pose.
constexpr int kMotionCut = 2, kMotionHold = 4;

// The buttons, by the frame each falls on.
constexpr int                                  kLeft = 0x8000, kCross = 0x40, kTriangle = 0x10, kCircle = 0x20;
constexpr std::array<std::pair<float, int>, 5> kKeys = {
    {{54.0f, kLeft}, {79.5f, kCross}, {87.5f, kTriangle}, {101.0f, kTriangle}, {115.0f, kCircle}}
};
constexpr float kFightPace = 0.9f;
// The sounds of its blows, by the steps of the fight.
constexpr std::array<std::pair<int, int>, 5> kBlows = {
    {{196, 155}, {226, 153}, {372, 153}, {426, 161}, {499, 160}}
};

enum : int {
    kGetLangCode = 1002,
    kDeleteChara = 47,
    kLoadSpriteTexture = 56,
    kNpcDrawShadow = 144,
    kNpcStop = 150,
    kAsqInit = 600,
    kAsqSyncChara = 601,
    kAsqSetPos = 602,
    kAsqSetRot = 609,
    kAsqTrigger = 612,
    kAsqStop = 614,
    kAsqNext = 615,
    kEbInit = 950,
    kEbSetKey = 951,
    kEbLoop = 952,
    kEbSetMotion = 953,
    kEbIntroStart = 955,
    kEbIntroLoop = 956,
    kEbIntroEnd = 957,
    kSetMainChr2 = 1067
};

// A command on a file or folder, after whole arguments.
void Named(stb::Writer &w, int command, std::initializer_list<int> arguments, std::string_view name) {
    w.PushInt(command);
    for (int argument : arguments) {
        w.PushInt(argument);
    }
    w.PushString(name);
    w.Ext(static_cast<int>(arguments.size()) + 2);
}

// A character's sequence: where it stands, and the motions it plays one after another, the last held.
void Sequence(stb::Writer &w, int sequence, int chara, const std::array<float, 3> &at, float yaw, int first, int count) {
    Command(w, kAsqInit, {sequence});
    Command(w, kAsqSyncChara, {sequence, chara});
    FloatCommand(w, kAsqSetPos, sequence, {at[0], at[1], at[2]});
    FloatCommand(w, kAsqSetRot, sequence, {0.0f, yaw, 0.0f});
    for (int i = 0; i < count; i++) {
        w.PushInt(i + 1 < count ? kAsqNext : kAsqStop);
        w.PushInt(sequence);
        w.PushInt(first + i);
        w.PushFloat(-1.0f);
        w.PushInt(kMotionHold | kMotionCut);
        w.Ext(5);
    }
}

// Waits while steps pass, doing what falls on each.
void Steps(stb::Writer &w, int local, int count) {
    w.UseLocals(local + 1);
    SetLocal(w, local, [&] { w.PushInt(0); });
    const int again = w.Mark(), done = w.MarkForward();
    w.PushLocal(local);
    w.PushInt(count);
    w.Compare(stb::kLessThan);
    w.JumpFalse(done);
    w.Yield();
    SetLocal(w, local, [&] {
        w.PushLocal(local);
        w.PushInt(1);
        w.Add();
    });
    w.Jump(again);
    w.Place(done);
}

} // namespace

const std::vector<std::string> &DuelSources() {
    static const std::vector<std::string> sources = {"dun/d02/event/d02eb02.chr", "opdat/dungeon/dungeon.pak", "opdat/dungeon/dungeon.pim",
                                                     "opdat/chara/01p19a5.chr", "opdat/chara/01p17a5.chr", "dun/monstor/e52a.chr"};
    return sources;
}

Bytes BuildDuel(const std::vector<Bytes> &s) {
    const ChrPack wolves = ChrPack::Parse(s[0]), room = ChrPack::Parse(s[1]), pictures = ChrPack::Parse(s[2]), leader_dance = ChrPack::Parse(s[3]),
                  dancer_dance = ChrPack::Parse(s[4]), monster = ChrPack::Parse(s[5]);
    const Rig first(wolves.Require("e07eb1.mds").Payload(), kWolf, &wolves.Require("e07eb1.mot"));
    const Rig second(wolves.Require("e07eb2.mds").Payload(), kWolf, &wolves.Require("e07eb2.mot"));
    const Rig leader(room.Require("01p19a.mds").Payload(), kLeader, &leader_dance.Require("01p19a5.mot"));
    const Rig dancer(monster.Require("e52a.mds").Payload(), kDancer);
    const Rig crowd(room.Require("01p17a.mds").Payload(), Names{}, &dancer_dance.Require("01p17a5.mot"));

    // How much nearer the ground her soles are to her toes' joints than the werewolf's, and his to his ankles'.
    constexpr double      kLeaderSole = -0.55, kDancerSole = 0.5;
    const int             leader_root = FindFrame(leader.frames, "ctr")->index;
    std::vector<Hips>     hips;
    std::vector<MotTrack> hers = Retargeted(first, leader, leader_root, kLeaderSole, &hips);
    AddDance(hers, leader, kLeaderDance);
    AddCloth(hers, leader, room.Require("01p19a.mds").Payload(), hips);
    AddCamera(hers, first);
    std::vector<MotTrack> theirs;
    AddDance(theirs, crowd, kDancerDance);

    std::vector<ChrRecord> records = {Settings("leader", "p19a01.img", "01p19a", "01p19a5", {"body", "maekake"}, true, true), Settings("dancer", "e52a01.img", "e52a", "", {}, true, false),
                                      Settings("crowd", "p17a01.img", "01p17a", "01p17a5", {"body"}, false, true)};
    for (const auto &[pack, name] : {
             std::pair{&room,         "01p19a.mds" },
             std::pair{&leader_dance, "01p19a5.bbp"},
             std::pair{&leader_dance, "01p19a5.wgt"},
             std::pair{&pictures,     "p19a01.img" },
             std::pair{&monster,      "e52a.mds"   },
             std::pair{&monster,      "e52a01.img" },
             std::pair{&room,         "01p17a.mds" },
             std::pair{&dancer_dance, "01p17a5.bbp"},
             std::pair{&dancer_dance, "01p17a5.wgt"},
             std::pair{&pictures,     "p17a01.img" }
    }) {
        records.push_back(pack->Require(name));
    }
    records.push_back(Motion("leader.mot", std::move(hers)));
    records.push_back(Motion("dancer.mot", Retargeted(second, dancer, dancer.joint[kHip], kDancerSole)));
    records.push_back(Motion("crowd.mot", std::move(theirs)));
    return ChrPack::Build(std::move(records));
}

void DuelScene(stb::Writer &w) {
    constexpr int   kLang = 2, kResult = 3, kStep = 4;
    constexpr float kUrnward = std::numbers::pi_v<float>, kYaw = static_cast<float>(kDuelYaw);
    w.UseLocals(kStep + 1);

    Command(w, kSetMainChr2, {0});
    w.Yield();
    Command(w, kClearVillagerBuff);
    Command(w, kClearEventBuff);
    // The duels' signs, in the player's language.
    Named(w, kSetCurrentDir, {}, "");
    w.PushInt(kGetLangCode);
    w.PushAddress(kLang);
    w.Ext(2);
    for (int language = 0; language <= 6; language++) {
        const int other = w.MarkForward();
        w.PushLocal(kLang);
        w.PushInt(language);
        w.Compare(stb::kEqual);
        w.JumpFalse(other);
        Named(w, kLoadChrFile, {}, language < 2 ? std::string("img/ebat.pak") : std::format("img_{}/ebat.pak", language));
        w.Place(other);
    }
    WaitFor(w, kLoadSync, false);
    Command(w, kActiveFileBuffer, {0, 0});
    Named(w, kLoadSpriteTexture, {}, "ebat.img");

    Named(w, kSetCurrentDir, {}, kDuelFolder);
    Named(w, kLoadChrFile, {}, kDuelPack);
    WaitFor(w, kLoadSync, false);
    Command(w, kActiveFileBuffer, {0, 0});
    Named(w, kLoadChara, {kLeaderNpc}, "leader.cfg");
    Named(w, kLoadChara, {kDancerNpc}, "dancer.cfg");
    Named(w, kLoadChara, {kCrowdNpc}, "crowd.cfg");
    Named(w, kSetCurrentDir, {}, "dun/d02/event/");
    Named(w, kLoadChrFile, {}, "d02ebc01d.chr");
    WaitFor(w, kLoadSync, false);
    Command(w, kActiveFileBuffer, {0, 0});
    Named(w, kLoadChara, {kPlayer}, "c01deb02.cfg");
    w.PushInt(kSetCameraSpeed);
    w.PushFloat(0.0f);
    w.Ext(2);

    // The end of the dance, the party looking on.
    Command(w, kNpcDraw, {0, kDancerNpc});
    FloatCommand(w, kSetNpcPos, kPlayer, {0.0f, 0.0f, kDuelZ});
    FloatCommand(w, kSetNpcRot, kPlayer, {0.0f, kUrnward, 0.0f});
    Command(w, kSetNpcMotion, {kPlayer, 0});
    Command(w, static_cast<int>(kShrineCrowdCommand), {1});
    Sequence(w, 0, kLeaderNpc, {0.0f, 0.0f, kLeaderZ}, kUrnward, kFightMotions, 2);
    Sequence(w, 1, kCrowdNpc, {0.0f, 0.0f, 0.0f}, 0.0f, 0, 2);
    Command(w, kAsqTrigger, {0});
    Command(w, kAsqTrigger, {1});
    Command(w, kFadeIn, {30});
    Steps(w, kStep, 2 * kDanceFrames - 100);
    Command(w, kEbIntroStart);
    WaitFor(w, kEbIntroLoop, true);
    Command(w, kEbIntroEnd);

    // The duel, again until it is won.
    const int fight = w.Mark();
    Command(w, static_cast<int>(kShrineCrowdCommand), {0});
    Command(w, kNpcDraw, {0, kCrowdNpc});
    Command(w, kNpcDraw, {1, kDancerNpc});
    const std::array<float, 3> here = {0.0f, 0.0f, kDuelZ};
    Sequence(w, 0, kPlayer, here, kYaw, kToanFight, kFightMotions);
    Sequence(w, 1, kLeaderNpc, here, kYaw, 0, kFightMotions);
    Sequence(w, 2, kDancerNpc, here, kYaw, 0, kFightMotions);
    w.PushInt(kEbInit);
    w.PushFloat(kFightPace);
    w.Ext(2);
    Command(w, kEbSetMotion, {kPlayer, kToanFight, kToanFight + 1, kToanFight + 2, kToanFight + 3, kToanFight + 4});
    for (const auto &[frame, button] : kKeys) {
        w.PushInt(kEbSetKey);
        w.PushFloat(frame);
        w.PushInt(button);
        w.Ext(3);
    }
    for (int sequence : {0, 1, 2}) {
        Command(w, kAsqTrigger, {sequence});
    }
    Command(w, kFadeIn, {10});
    SetLocal(w, kResult, [&] { w.PushInt(0); });
    SetLocal(w, kStep, [&] { w.PushInt(0); });
    const int again = w.Mark(), over = w.MarkForward();
    w.PushLocal(kResult);
    w.PushInt(0);
    w.Compare(stb::kEqual);
    w.JumpFalse(over);
    w.PushInt(kEbLoop);
    w.PushAddress(kResult);
    w.Ext(2);
    w.Yield();
    SetLocal(w, kStep, [&] {
        w.PushLocal(kStep);
        w.PushInt(1);
        w.Add();
    });
    for (const auto &[step, sound] : kBlows) {
        const int skip = w.MarkForward();
        w.PushLocal(kStep);
        w.PushInt(step);
        w.Compare(stb::kEqual);
        w.JumpFalse(skip);
        Command(w, kPlaySe, {sound});
        w.Place(skip);
    }
    w.Jump(again);
    w.Place(over);

    Command(w, kFadeOut, {30});
    WaitFor(w, kCheckFade, true);
    for (int sequence : {0, 1, 2}) {
        Command(w, kAsqInit, {sequence});
    }
    const int won = w.MarkForward();
    w.PushLocal(kResult);
    w.PushInt(0);
    w.Compare(stb::kLessThan);
    w.JumpFalse(won);
    w.Jump(fight);
    w.Place(won);
    for (int npc : {kLeaderNpc, kDancerNpc, kCrowdNpc}) {
        Command(w, kNpcDraw, {0, npc});
        Command(w, kDeleteChara, {npc});
    }
}

} // namespace expanded
