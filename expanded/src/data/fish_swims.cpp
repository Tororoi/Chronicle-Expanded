#include "expanded/data/fish_swims.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <format>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <utility>

#include "expanded/data/cfg_text.hpp"
#include "expanded/data/chr_pack.hpp"
#include "expanded/data/gemron_parts.hpp"
#include "expanded/data/model_parts.hpp"

namespace expanded {

namespace {

using namespace fish_swim;

constexpr const char *kFishFolder = "expanded/fish/";
constexpr const char *kCfg = "info.cfg";
constexpr int         kFirstFrame = 200; // the first swim's, past the disc's last (187); the next kGap after its end
constexpr int         kGap = 6;
constexpr double      kStill = 1e-5;       // a joint turned or moved no more than this in any swim keeps its bind
constexpr double      kPivot = 0.35;       // the body pitches and rolls about here, in body lengths from the nose
constexpr int         kArchSamples = 16;   // of a motion, for a ribbon's average
constexpr const char *kStretched = "eff3"; // the far end of Negie's thread
constexpr double      kTurn = 2.0 * std::numbers::pi;
constexpr Vec3        kX = {1, 0, 0}, kY = {0, 1, 0}, kZ = {0, 0, 1};
constexpr const char *kSwimNames[kFishSwims] = {"cruise", "chase", "hover"};

double Degrees(double radians) {
    return radians * (180.0 / std::numbers::pi);
}

void SetRotation(Mat4 &m, const Mat3 &r) {
    for (std::size_t i = 0; i < 3; i++) {
        std::copy(r[i].begin(), r[i].end(), m[i].begin());
    }
}

// A chain of turns: each after the one before (row vectors).
Mat3 Turns(std::initializer_list<Mat3> turns) {
    Mat3 out = kIdentity;
    for (const Mat3 &turn : turns) {
        out = MatMul(out, turn);
    }
    return out;
}

// An angling model: its frames, its bind pose, the disc's motions, and its gait's joints as frame indices.
class Fish {
public:
    Fish(const Rig &rig, const ChrPack &pack) : rig_(rig) {
        const std::string code = rig.code;
        frames = ReadMdsSkeleton(pack.Require(code + ".mds").Payload());
        mot = MotFile::FromRecord(pack.Require(code + ".mot"));
        ReadKeys(ToText(pack.Require(kCfg).Payload()));
        auto mesh = std::ranges::find_if(frames, [](const MdsFrame &f) { return f.mesh != 0 && (f.name.substr(0, f.name.find("__")) == "skin" || f.name == "obj9" || f.name == "obj12"); });
        if (mesh == frames.end() || mesh->parent < 0) {
            Bad(code + " has no skin");
        }
        skin = mesh->index;
        ReadBind(pack.Require(code + ".bbp").Payload());

        for (int number : rig.spine) {
            spine.push_back(Joint(number));
        }
        jaw = Joint(rig.jaw);
        for (const auto &sides : rig.fins) {
            std::vector<Chain> &fin = fins.emplace_back();
            for (const Chain &chain : sides) {
                Chain &joints = fin.emplace_back();
                for (int number : chain) {
                    joints.push_back(Joint(number));
                    driven.insert(joints.back());
                }
            }
        }
        driven.insert(spine.begin(), spine.end());
        Measure(pack.Require(code + ".mds").Payload());
    }

    std::size_t Size() const { return frames.size(); }

    int Parent(int i) const { return frames[std::size_t(i)].parent; }

    // The pose at t (0 to 1) of a loop: every frame's local.
    std::vector<Mat4> Pose(double t, const Gait &gait) const {
        std::map<int, Mat3> posed; // a joint's turn against its parent's, from the bind pose, about the model's axes
        std::map<int, Mat3> body;  // a spine joint's whole turn
        const double        width = 1.0 + gait.burst.At(t);
        auto                side = [&](double s) {
            const auto &e = gait.envelope;
            return length * width * (e[0] + s * (e[1] + s * (e[2] + s * e[3]))) *
                   std::sin(kTurn * (gait.beats * t - s / gait.wave + gait.phase));
        };
        std::vector<double> yaw;
        for (std::size_t k = 0; k < spine.size(); k++) {
            const double from = along[k], to = along[k + 1];
            yaw.push_back(Degrees(std::atan2(side(to) - side(from), (to - from) * length)));
        }
        const std::size_t last = yaw.size() - 1;
        yaw[last] = yaw[last - 1] + (yaw[last] - yaw[last - 1]) * gait.tail;
        const Mat3 base = Turns({RotAbout(kZ, gait.roll.At(t)), RotAbout(kX, -gait.pitch.At(t))});
        for (std::size_t k = 0; k < spine.size(); k++) {
            const Mat3 twist = gait.twist.empty() ? kIdentity : RotAbout(kZ, gait.twist[k].At(t));
            body[spine[k]] = Turns({twist, RotAbout(kY, -yaw[k]), base});
        }
        for (std::size_t f = 0; f < fins.size(); f++) {
            MoveFin(fins[f], gait.fins[f], t, posed);
        }
        posed[jaw] = gait.jaw_original ? AsOriginal(jaw, gait.jaw_original, t) : RotAbout(kX, gait.jaw.At(t));
        if (rig_.crest != 0) {
            posed[Joint(rig_.crest)] = RotAbout(kX, gait.crest.At(t));
        }

        std::vector<Mat4> local = bind;
        std::vector<Mat3> turn(Size());
        for (std::size_t i = 0; i < Size(); i++) {
            const int  up = frames[i].parent;
            const Mat3 above = up < 0 ? kIdentity : turn[std::size_t(up)];
            const auto own = body.find(int(i)), moved = posed.find(int(i));
            turn[i] = own != body.end() ? own->second : moved != posed.end() ? MatMul(moved->second, above)
                                                                             : above;
            if (own != body.end() || moved != posed.end()) {
                SetRotation(local[i], MatMul(MatMul(BindRotation(int(i)), turn[i]), Transpose(MatMul(BindRotation(up), above))));
            }
        }
        if (gait.stretch.mean != 1.0 || gait.stretch.amp != 0.0) {
            const std::size_t end = std::size_t(FrameNamed(kStretched));
            for (std::size_t c = 0; c < 3; c++) {
                local[end][3][c] = bind[end][3][c] * gait.stretch.At(t);
            }
        }
        // The chain's root carries the nose's recoil and the bob, and turns the body about its middle, not its nose.
        const int  root = Parent(spine[0]);
        const Vec3 nose = TransOf(world[std::size_t(spine[0])]), middle = {0.0, nose[1], nose[2] - kPivot * length};
        const Vec3 arm = Add(nose, Scale(middle, -1.0)), swung = MatVec(Transpose(base), arm);
        const Vec3 off = Add({side(0.0), gait.bob.At(t), 0.0}, Add(swung, Scale(arm, -1.0)));
        const Vec3 moved = MatVec(BindRotation(Parent(root)), off); // back through the parent's rotation
        for (std::size_t c = 0; c < 3; c++) {
            local[std::size_t(root)][3][c] += moved[c];
        }
        return local;
    }

    std::vector<MdsFrame> frames;
    MotFile               mot;
    std::vector<Mat4>     bind;
    int                   skin = 0;

private:
    int FrameNamed(std::string_view name) const {
        const MdsFrame *frame = FindFrame(frames, name);
        if (frame == nullptr) {
            Bad(std::format("{} has no {}", rig_.code, name));
        }
        return frame->index;
    }

    int Joint(int number) const { return FrameNamed(std::format("jnt{}_1", number)); }

    Mat3 BindRotation(int i) const { return i < 0 ? kIdentity : RotOf(world[std::size_t(i)]); }

    std::vector<Mat4> World(const std::vector<Mat4> &local) const {
        std::vector<Mat4> out;
        for (std::size_t i = 0; i < Size(); i++) {
            out.push_back(frames[i].parent < 0 ? local[i] : MatMulExact(local[i], out[std::size_t(frames[i].parent)]));
        }
        return out;
    }

    // The disc's KEY lines' first and last frames.
    void ReadKeys(const std::string &cfg) {
        const std::size_t end = cfg.find("MOTION_END");
        for (std::size_t at = cfg.find("KEY_START"); (at = cfg.find('\n', at)) < end;) {
            at = std::min(cfg.find_first_not_of(" \t", at + 1), cfg.size());
            int first = 0, last = 0;
            if (cfg.compare(at, 3, "KEY") == 0 && std::sscanf(cfg.c_str() + at + 3, " %d, %d", &first, &last) == 2) {
                keys_.emplace_back(first, last);
            }
        }
        if (keys_.size() != kSwimCruise) {
            Bad(std::format("{} has {} motions, not the disc's {}", rig_.code, keys_.size(), int(kSwimCruise)));
        }
    }

    // The .bbp's pose, an empty matrix standing for the .mds's own; the skin and its parent as the .mds rests them, as
    // the engine hangs the skin (MotionProc2).
    void ReadBind(const Bytes &bbp) {
        for (std::size_t i = 0; i < Size(); i++) {
            Mat4 m{};
            bool empty = true;
            for (std::size_t c = 0; c < 16; c++) {
                m[c / 4][c % 4] = GetF32(bbp, i * bbp::kEntry + c * 4);
                empty = empty && m[c / 4][c % 4] == 0.0;
            }
            bind.push_back(empty || int(i) == skin || int(i) == Parent(skin) ? frames[i].local : m);
        }
        world = World(bind);
    }

    // The body's length, nose joint to the hindmost vertex, and how far along it each spine joint sits.
    void Measure(const Bytes &mds) {
        const double nose = world[std::size_t(spine[0])][3][2];
        double       tail = nose;
        for (const MdsFrame &frame : frames) {
            if (frame.mesh != 0) {
                for (const auto &p : MdtMesh::Parse(MdtAt(mds, std::size_t(frame.mesh))).positions) {
                    tail = std::min(tail, XformPt(world[std::size_t(frame.index)], {p[0], p[1], p[2]})[2]);
                }
            }
        }
        length = nose - tail;
        for (int joint : spine) {
            along.push_back((nose - world[std::size_t(joint)][3][2]) / length);
        }
        along.push_back(1.0);
    }

    // The disc's motion key at phase (0 to 1) of it: every frame in the world.
    std::vector<Mat4> Original(int key, double phase) const {
        const auto [first, last] = keys_.at(std::size_t(key));
        const double      frame = first + phase * (last - first);
        std::vector<Mat4> local;
        for (const MdsFrame &f : frames) {
            local.push_back(f.local);
        }
        for (const MotTrack &track : mot.tracks) {
            if (track.w2 == mot::kRotation) {
                SetRotation(local[track.w0], QuatToMat(TrackAt(track, frame)));
            } else if (track.w2 == mot::kTranslation) {
                const Vec4 at = TrackAt(track, frame);
                std::copy_n(at.begin(), 3, local[track.w0][3].begin());
            }
        }
        return World(local);
    }

    // Joint i's turn in the disc's motion, from its bind pose, against the nearest joint above it that swims.
    Mat3 AsOriginal(int i, const fish_swim::Original &original, double t) const {
        const double            phase = original.repeats * t;
        const std::vector<Mat4> pose = Original(original.key, phase - std::floor(phase + 1e-9));
        auto                    turn = [&](int j) { return MatMul(Transpose(BindRotation(j)), RotOf(pose[std::size_t(j)])); };
        int                     up = Parent(i);
        while (up >= 0 && !driven.contains(up)) {
            up = Parent(up);
        }
        return up >= 0 ? MatMul(turn(i), Transpose(turn(up))) : turn(i);
    }

    // How far above level each segment of a chain stands, degrees.
    std::vector<double> Elevations(const std::vector<Mat4> &pose, const Chain &chain) const {
        Chain ends = chain;
        ends.push_back(int(std::ranges::find(frames, chain.back(), &MdsFrame::parent) - frames.begin()));
        std::vector<double> out;
        for (std::size_t q = 0; q < chain.size(); q++) {
            const Vec3 d = Add(TransOf(pose.at(std::size_t(ends[q + 1]))), Scale(TransOf(pose[std::size_t(ends[q])]), -1.0));
            out.push_back(Degrees(std::atan2(d[1], std::sqrt(d[0] * d[0] + d[2] * d[2]))));
        }
        return out;
    }

    void MoveRibbon(const Chain &chain, const Ribbon &ribbon, double t, std::map<int, Mat3> &posed) const {
        const std::vector<double> rest = Elevations(world, chain);
        std::vector<double>       held(chain.size());
        for (int q = 0; q < kArchSamples; q++) {
            const std::vector<double> at = Elevations(Original(ribbon.key, double(q) / kArchSamples), chain);
            for (std::size_t k = 0; k < chain.size(); k++) {
                held[k] += at[k] / kArchSamples;
            }
        }
        Mat3 before = kIdentity;
        for (std::size_t q = 0; q < chain.size(); q++) {
            const double u = double(q) / double(chain.size() - 1), wave = ribbon.cycles * t - ribbon.waves * u;
            const double swing = (ribbon.root + (ribbon.tip - ribbon.root) * u) * std::sin(kTurn * wave);
            const double nod = ribbon.nod * u * std::sin(kTurn * (wave + 0.25));
            const double up = Radians(rest[q]);
            const Mat3   turn = Turns({RotAbout({0.0, std::cos(up), std::sin(up)}, swing), RotAbout(kX, held[q] - rest[q] + nod)});
            posed[chain[q]] = MatMul(turn, Transpose(before));
            before = turn;
        }
    }

    void MoveFin(const std::vector<Chain> &sides, const Stroke &stroke, double t, std::map<int, Mat3> &posed) const {
        if (stroke.ribbon) {
            MoveRibbon(sides[0], stroke.ribbon, t, posed);
            return;
        }
        for (std::size_t s = 0; s < sides.size(); s++) {
            const double sign = s == 0 ? 1.0 : -1.0;
            for (std::size_t q = 0; q < sides[s].size(); q++) {
                const int joint = sides[s][q];
                if (stroke.original) {
                    posed[joint] = AsOriginal(joint, stroke.original, t);
                    continue;
                }
                const double late = stroke.alt * double(s) + stroke.lag * double(q);
                auto         at = [&](Wave wave) {
                    wave.phase -= late;
                    return q == 0 ? wave.At(t) : (wave.At(t) - wave.mean) * stroke.tip;
                };
                const double curl = q == 0 ? 0.0 : stroke.curl;
                posed[joint] = sides.size() == 2 ? Turns({RotAbout(kX, at(stroke.twist)), RotAbout(kZ, -sign * at(stroke.lift)),
                                                          RotAbout(kY, sign * at(stroke.sweep)), RotAbout(kZ, -sign * curl)})
                                                 : Turns({RotAbout(kY, at(stroke.wag)), RotAbout(kX, at(stroke.rake) + curl)});
            }
        }
    }

    const Rig                       &rig_;
    std::vector<std::pair<int, int>> keys_;
    std::vector<Mat4>                world; // the bind pose's
    Chain                            spine;
    int                              jaw = 0;
    std::vector<std::vector<Chain>>  fins;
    std::set<int>                    driven; // the joints the swims turn, but the jaw
    double                           length = 0;
    std::vector<double>              along;
};

struct Clip {
    int                            first, last;
    std::vector<std::vector<Mat4>> poses; // each frame's, the last the first again
};

double Farthest(const Vec4 &a, const Vec4 &b) {
    double most = 0;
    for (std::size_t c = 0; c < 4; c++) {
        most = std::max(most, std::fabs(a[c] - b[c]));
    }
    return most;
}

// The skin's solved weights as a .wgt: a track for the skin's parent, then for each joint under it (as the engine walks
// them, those weighing nothing too).
MotFile WeightFile(const Fish &fish, std::span<const Weight> weights, const MotTrack &like) {
    std::set<int> under = {fish.Parent(fish.skin)};
    for (const MdsFrame &frame : fish.frames) {
        if (under.contains(frame.parent) && frame.mesh == 0) {
            under.insert(frame.index);
        }
    }
    MotFile file;
    for (int bone : under) {
        MotTrack track{std::uint32_t(fish.skin), std::uint32_t(bone), mot::kWeight, MotKeyframe::kSize, like.w6, like.w7, {}};
        for (const Weight &weight : weights) {
            if (weight.bone == bone) {
                track.keys.push_back(MotKeyframe::Make(std::uint32_t(weight.vertex), {weight.percent, 0, 0, 0}));
            }
        }
        file.tracks.push_back(std::move(track));
    }
    return file;
}

// The bind pose as a .bbp: a skin's weights take it from there, and a pack without weights has it empty.
Bytes BindFile(const std::vector<Mat4> &bind) {
    Bytes out(bind.size() * bbp::kEntry);
    for (std::size_t i = 0; i < bind.size(); i++) {
        for (std::size_t c = 0; c < 16; c++) {
            SetF32(out, i * bbp::kEntry + c * 4, static_cast<float>(bind[i][c / 4][c % 4]));
        }
    }
    return out;
}

// Keys every track over the clips: a joint that moves on every frame, one that does not at the clip's ends (past its last
// key a track would keep the pose it was left in). A joint that moves without a track gets one, at rest over the disc's
// motions.
void KeyClips(MotFile &mot, const Fish &fish, const std::vector<Clip> &clips) {
    std::uint32_t end = 0;
    for (const MotTrack &track : mot.tracks) {
        end = std::max(end, track.keys.empty() ? 0 : track.keys.back().Frame());
    }
    if (mot.tracks.empty() || end >= std::uint32_t(kFirstFrame)) {
        Bad(std::format("the fish's motions run to frame {}", end));
    }
    const std::uint32_t                               tag6 = mot.tracks[0].w6, tag7 = mot.tracks[0].w7;
    std::set<std::pair<std::uint32_t, std::uint32_t>> moving; // joint, channel
    for (const Clip &clip : clips) {
        for (const std::vector<Mat4> &pose : clip.poses) {
            for (std::size_t i = 0; i < fish.Size(); i++) {
                for (std::size_t row = 0; row < 4; row++) {
                    if (Farthest(pose[i][row], fish.bind[i][row]) > kStill) {
                        moving.emplace(std::uint32_t(i), row < 3 ? mot::kRotation : mot::kTranslation);
                    }
                }
            }
        }
    }
    auto value = [](const Mat4 &local, std::uint32_t channel) -> Vec4 {
        return channel == mot::kRotation      ? MatToQuat(RotOf(local))
               : channel == mot::kTranslation ? Vec4{local[3][0], local[3][1], local[3][2], 0.0}
                                              : Vec4{1.0, 1.0, 1.0, 0.0};
    };
    for (const auto &[joint, channel] : moving) {
        if (mot.TrackBy(joint, channel) == nullptr) {
            const Vec4 rest = value(fish.frames[joint].local, channel);
            mot.tracks.push_back({
                joint, 0, channel, MotKeyframe::kSize, tag6, tag7, {MotKeyframe::Make(0, rest), MotKeyframe::Make(end, rest)}
            });
        }
    }
    for (MotTrack &track : mot.tracks) {
        for (const Clip &clip : clips) {
            const int           length = clip.last - clip.first, step = moving.contains({track.w0, track.w2}) ? 1 : length;
            std::optional<Vec4> before;
            for (int q = 0; q <= length; q += step) {
                Vec4 v = value(clip.poses[std::size_t(q)][track.w0], track.w2);
                if (track.w2 == mot::kRotation && before && Dot(v, *before) < 0) { // the quaternion on the last key's side
                    for (double &x : v) {
                        x = -x;
                    }
                }
                before = v;
                track.keys.push_back(MotKeyframe::Make(std::uint32_t(clip.first + q), v));
            }
        }
    }
}

} // namespace

double fish_swim::Wave::At(double t) const {
    return amp == 0.0 ? mean : mean + amp * std::sin(kTurn * (cycles * t + phase));
}

std::string FishSwimFile(std::string_view disc_path) {
    return kFishFolder + std::string(disc_path.substr(disc_path.find_last_of('/') + 1));
}

Bytes BuildFishSwims(const fish_swim::Rig &rig, std::span<const unsigned char> disc) {
    ChrPack           pack = ChrPack::Parse(disc);
    const Fish        fish(rig, pack);
    std::vector<Clip> clips;
    std::string       lines;
    int               frame = kFirstFrame;
    for (std::size_t k = 0; k < rig.gaits.size(); k++) {
        const Gait &gait = rig.gaits[k];
        Clip       &clip = clips.emplace_back(Clip{frame, frame + gait.frames, {}});
        for (int q = 0; q <= gait.frames; q++) {
            clip.poses.push_back(fish.Pose(double(q % gait.frames) / gait.frames, gait));
        }
        lines += std::format("KEY\t{},\t{},\t{:.3f},\t//{}\r\n", clip.first, clip.last, gait.frames / (gait.seconds * 60.0), kSwimNames[k]);
        frame = clip.last + kGap;
    }
    MotFile mot = fish.mot;
    if (std::span<const Weight> weights = SolvedWeights(rig.code); !weights.empty()) {
        // The skin's vertex tracks, which run past every joint, give way to its weights.
        std::erase_if(mot.tracks, [](const MotTrack &track) { return track.w2 == mot::kVertex; });
        pack.Require(std::string(rig.code) + ".wgt").ReplacePayload(WeightFile(fish, weights, fish.mot.tracks[0]).BuildPayload());
        pack.Require(std::string(rig.code) + ".bbp").ReplacePayload(BindFile(fish.bind));
    }
    KeyClips(mot, fish, clips);
    pack.Require(std::string(rig.code) + ".mot").ReplacePayload(mot.BuildPayload());
    ChrRecord &cfg = pack.Require(kCfg);
    cfg.ReplacePayload(AppendCfgKeys(cfg.Payload(), lines));
    return pack.Rebuild();
}

std::vector<DataBuild> FishSwimBuilds() {
    std::vector<DataBuild> builds;
    for (const fish_swim::Rig &rig : fish_swim::Rigs()) {
        const std::string disc = std::format("chara/{}.chr", rig.code);
        builds.push_back(DataBuild::FromSources(rig.code, FishSwimFile(disc), {disc},
                                                [&rig](const std::vector<Bytes> &s) { return BuildFishSwims(rig, s[0]); }));
    }
    return builds;
}

} // namespace expanded
