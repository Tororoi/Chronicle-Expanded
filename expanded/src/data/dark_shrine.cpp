#include "expanded/data/dark_shrine.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <functional>
#include <initializer_list>
#include <locale>
#include <numbers>
#include <set>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "expanded/data/chr_pack.hpp"
#include "expanded/data/dark_shrine_models.hpp"
#include "expanded/data/fishing_scripts.hpp"
#include "expanded/data/fishing_spots.hpp"
#include "expanded/data/mes.hpp"
#include "expanded/data/model_parts.hpp"
#include "expanded/data/shrine_duel.hpp"
#include "expanded/data/stb.hpp"
#include "expanded/data/town_scene.hpp"
#include "expanded/data/town_script.hpp"

namespace expanded {

namespace {

using namespace town_script;
using scene::Triangle;

// A town's arrival runs this label.
constexpr std::uint32_t kArrivalLabel = 128;
// Inside the door.
constexpr float kArrivalZ = 700.0f;
// The exit's part in the mapinfo's order, and its clock's two hands, hidden until the Clock Hands are used.
constexpr int kExitPart = 2;
// The clock's messages, the Gallery of Time's own (kGallery...): that it has no hands, without the hint after it of a
// button that only works on its floors; that they are put in; and whether to touch its face.
constexpr int kNoClockHandsMessage = 30, kClockHandsMessage = 31, kTouchClockMessage = 32;
constexpr int kGalleryNoHandsMessage = 10, kGalleryHandsMessage = 11, kGalleryTouchMessage = 12;
// Its picture banks: the room's two, the scaffold's and exit's two (off a town and off the dungeon), and the
// castle's purple flames'.
constexpr std::array<const char *, 4> kBanks = {"i01t01.img", "i01t02.img", "s521.img", "s522.img"};
constexpr const char                 *kFireBank = "fire.img";

// The map's flags, each clear on arrival: the chest opened, and the Clock Hands put in.
constexpr int kChestFlag = 1, kHandsFlag = 2;

// Object handle handle = the exit's frame.
void HandOfClock(stb::Writer &w, int handle, const char *frame) {
    w.PushInt(kHobjFixParts);
    w.PushInt(handle);
    w.PushInt(kExitPart);
    w.PushString(frame);
    w.Ext(4);
}

void ClockHands(stb::Writer &w, bool shown) {
    HandOfClock(w, 0, shrine::kLongHand);
    HandOfClock(w, 1, shrine::kShortHand);
    Command(w, kObjDraw, {shown ? 1 : 0, 0, 1});
}

// The chest is full on every visit: the way out takes its Clock Hands each time.
stb::Writer Arrival() {
    stb::Writer w;
    for (int flag : {kChestFlag, kHandsFlag}) {
        Command(w, kSSetMapFlag, {flag, 1}); // which clears it: the command stores its opposite
    }
    ClockHands(w, false);
    WorldCoordinates(w);
    FloatCommand(w, kSetNpcPos, -1, {0.0f, 0.0f, kArrivalZ});
    FloatCommand(w, kSetNpcRot, -1, {0.0f, std::numbers::pi_v<float>, 0.0f});
    w.PushInt(kResetCameraAngle);
    w.PushFloat(std::numbers::pi_v<float>);
    w.Ext(2);
    Command(w, kLoadBgm, {kShrineMusic});
    WaitFor(w, kLoadSndSync, false);
    Command(w, kPlayBgm, {0});
    Command(w, kFadeIn, {60});
    w.Yield();
    End(w);
    return w;
}

// The scene at a dungeon floor's exit, as the Gallery of Time's has it: the hands of the clock turn, faster and faster, a
// light opens before its face and the party goes into it.
void ClockScene(stb::Writer &w, int local) {
    constexpr int   kSceneSound = 33, kSceneFrames = 400, kLightAt = 200, kWhiteAt = 60, kHoldFrames = 120;
    constexpr float kGather = 0.003f, kFastest = 2.0f, kHoursPerTurn = 12.0f;
    const int       frames = local, turned = local + 1, pace = local + 2;
    w.UseLocals(pace + 1);
    auto wait = [&](int count) {
        SetLocal(w, frames, [&] { w.PushInt(count); });
        const int again = w.Mark(), done = w.MarkForward();
        w.PushLocal(frames);
        w.PushInt(0);
        w.Compare(stb::kGreaterThan);
        w.JumpFalse(done);
        w.Yield();
        SetLocal(w, frames, [&] {
            w.PushLocal(frames);
            w.PushInt(1);
            w.Subtract();
        });
        w.Jump(again);
        w.Place(done);
    };
    auto set_float = [&](int to, const std::function<void()> &push) {
        w.PushAddressFloat(to);
        push();
        w.Store();
        w.Pop();
    };

    Command(w, kFadeOut, {30});
    WaitFor(w, kCheckFade, true);
    Command(w, kLoadSpecialSe, {kSceneSound});
    WaitFor(w, kLoadSndSync, false);
    w.PushInt(kSetCurrentDir);
    w.PushString("dun/d06/effect/");
    w.Ext(2);
    w.PushInt(kLoadChrFile);
    w.PushString("e501ex2.chr");
    w.Ext(2);
    WaitFor(w, kLoadSync, false);
    Command(w, kActiveFileBuffer, {0, 0});
    w.PushInt(kLoadChara);
    w.PushInt(0);
    w.PushString("info.cfg");
    w.Ext(3);
    Command(w, kNpcDraw, {0, 0});
    Command(w, kNpcDraw, {0, -1});
    // What follows is placed from the top of the ramp, before the clock.
    w.PushInt(kSetWorldCoord);
    for (float value : {shrine::kExitAt[0], shrine::kExitAt[1] + 8.28f, shrine::kExitAt[2] + 10.0f, 0.0f, 0.0f, 0.0f}) {
        w.PushFloat(value);
    }
    w.Ext(7);
    for (auto [command, z] : {
             std::pair{kSetCameraPos, 50.0f},
             std::pair{kSetCameraRef, 0.0f }
    }) {
        w.PushInt(command);
        for (float value : {0.0f, 25.0f, z}) {
            w.PushFloat(value);
        }
        w.Ext(4);
    }
    w.PushInt(kSetCameraSpeed);
    w.PushFloat(0.0f);
    w.Ext(2);
    FloatCommand(w, kSetNpcPos, 0, {0.0f, 25.0f, 0.0f});
    FloatCommand(w, kSetNpcRot, 0, {0.0f, 0.0f, 0.0f});
    FloatCommand(w, kSetNpcScale, 0, {0.5f, 0.5f, 0.5f});
    w.Yield();
    Command(w, kFadeIn, {30});
    HandOfClock(w, 0, shrine::kLongHand);
    HandOfClock(w, 1, shrine::kShortHand);
    wait(kHoldFrames);

    set_float(turned, [&] { w.PushFloat(0.0f); });
    set_float(pace, [&] { w.PushFloat(0.0f); });
    Command(w, kPlaySpecialSe, {kSceneSound});
    SetLocal(w, frames, [&] { w.PushInt(kSceneFrames); });
    const int again = w.Mark(), over = w.MarkForward();
    w.PushLocal(frames);
    w.PushInt(0);
    w.Compare(stb::kGreaterOrEqual);
    w.JumpFalse(over);
    set_float(turned, [&] {
        w.PushLocalFloat(turned);
        w.PushLocalFloat(pace);
        w.Add();
    });
    set_float(pace, [&] {
        w.PushLocalFloat(pace);
        w.PushFloat(kGather);
        w.Add();
    });
    const int slow = w.MarkForward();
    w.PushLocalFloat(pace);
    w.PushFloat(kFastest);
    w.Compare(stb::kGreaterThan);
    w.JumpFalse(slow);
    set_float(pace, [&] { w.PushFloat(kFastest); });
    w.Place(slow);
    for (int hand : {0, 1}) {
        w.PushInt(kSetObjRot);
        w.PushInt(hand);
        w.PushFloat(0.0f);
        w.PushFloat(0.0f);
        w.PushLocalFloat(turned);
        if (hand == 1) {
            w.PushFloat(kHoursPerTurn);
            w.Divide();
        }
        w.Ext(5);
    }
    w.Yield();
    SetLocal(w, frames, [&] {
        w.PushLocal(frames);
        w.PushInt(1);
        w.Subtract();
    });
    auto at_frame = [&](int frame, const std::function<void()> &then) {
        const int skip = w.MarkForward();
        w.PushLocal(frames);
        w.PushInt(frame);
        w.Compare(stb::kEqual);
        w.JumpFalse(skip);
        then();
        w.Place(skip);
    };
    at_frame(kLightAt, [&] {
        Command(w, kNpcDraw, {1, 0});
        w.PushInt(kSetNpcMotion);
        w.PushInt(0);
        w.PushInt(3);
        w.PushFloat(-1.0f);
        w.PushInt(4);
        w.Ext(5);
    });
    at_frame(kWhiteAt, [&] { Command(w, kFadeOut, {60, 255, 255, 255}); });
    w.Jump(again);
    w.Place(over);
}

// At the clock, as at any dungeon floor's exit: the "!", and on Cross its Clock Hands put in; once they are, whether to touch
// its face, the scene, and the game's own window of the next floor or the way out.
stb::Writer FloorExit(std::size_t menu) {
    constexpr int kPad = 0, kHave = 2, kScratch = 3, kScene = 4;
    constexpr int kTouch = 0, kLeave = 2;
    stb::Writer   w;
    w.UseLocals(2);
    Command(w, kDrawExclamationMark);
    w.PushInt(kGetPadDown);
    w.PushAddress(kPad);
    w.Ext(2);
    w.PushLocal(kPad);
    w.PushInt(kPadCross);
    w.And();
    const int idle = w.MarkForward();
    w.JumpFalse(idle);

    Command(w, kSetNpcMotion, {-1, 0});
    w.UseLocals(kHave + 1);
    w.PushInt(kSGetMapFlag);
    w.PushInt(kHandsFlag);
    w.PushAddress(kHave);
    w.Ext(3);
    const int in_place = w.MarkForward();
    w.PushLocal(kHave); // the flag's opposite
    w.JumpFalse(in_place);

    w.PushInt(kSItemCheck);
    w.PushInt(kClockHands);
    w.PushAddress(kHave);
    w.Ext(3);
    const int have = w.MarkForward();
    w.PushLocal(kHave);
    w.PushInt(0);
    w.Compare(stb::kLessThan);
    w.JumpFalse(have);
    ShowMessage(w, kNoClockHandsMessage, kScratch);
    End(w);
    w.Place(have);
    Command(w, kSItemLost, {kClockHands});
    Command(w, kSSetMapFlag, {kHandsFlag, 0});
    ClockHands(w, true);
    ShowMessage(w, kClockHandsMessage, kScratch);
    End(w);

    w.Place(in_place);
    ChooseLine(w, kTouchClockMessage, 2, kHave, menu);
    CloseWindow(w);
    const int touched = w.MarkForward();
    w.PushLocal(kHave);
    w.PushInt(kTouch);
    w.Compare(stb::kEqual);
    w.JumpTrue(touched);
    End(w);
    w.Place(touched);

    ClockScene(w, kScene);
    w.Yield();
    w.PushInt(kOpenEscapeWindow);
    w.PushAddress(kHave);
    w.Ext(2);
    w.Yield();
    const int next = w.MarkForward();
    w.PushLocal(kHave);
    w.PushInt(kLeave);
    w.Compare(stb::kEqual);
    w.JumpFalse(next);
    Command(w, kMapJump, {kCastleEntrance + 1});
    w.Yield();
    End(w);
    w.Place(next);
    Command(w, kSetDungeonFloor, {kFloorAfterShrine});
    Command(w, kMapJump, {kGalleryOfTimeJump});
    w.Yield();
    w.Place(idle);
    End(w);
    return w;
}

// The chest opened: its scene, a step a frame, then the party's camera again.
stb::Writer ChestScene() {
    constexpr int kDone = 0;
    stb::Writer   w;
    w.UseLocals(1);
    const int again = w.Mark();
    w.PushInt(static_cast<int>(kShrineChestCommand));
    w.PushAddress(kDone);
    w.Ext(2);
    w.Yield();
    w.PushLocal(kDone);
    w.JumpFalse(again);
    End(w);
    return w;
}

// An event script with no labels: a town's header and nothing after it.
Bytes EmptyScript(std::span<const unsigned char> any) {
    std::size_t base = stb::CodeBase(any);
    Bytes       out(any.begin(), any.begin() + static_cast<std::ptrdiff_t>(base));
    Set32(out, stb::kLabelTableAt, static_cast<std::uint32_t>(base));
    Set32(out, stb::kLabelCountAt, 0);
    return out;
}

// The urn's inside, for the float and the fish: a tube round the liquid and its floor.
std::vector<Triangle> UrnCollision(const FishingSpot &spot) {
    constexpr int         kSides = 16;
    constexpr double      kTop = 90.0;
    std::vector<Triangle> out;
    const double          radius = spot.pool, floor = spot.ground;
    for (int i = 0; i < kSides; i++) {
        const double      a = 2.0 * std::numbers::pi * i / kSides, b = 2.0 * std::numbers::pi * (i + 1) / kSides;
        const double      ax = radius * std::cos(a), az = radius * std::sin(a), bx = radius * std::cos(b), bz = radius * std::sin(b);
        const scene::Vec3 low_a = {ax, floor, az}, low_b = {bx, floor, bz}, top_a = {ax, kTop, az}, top_b = {bx, kTop, bz};
        out.push_back({low_a, low_b, top_b});
        out.push_back({low_a, top_b, top_a});
        out.push_back({
            scene::Vec3{0.0, floor, 0.0},
            low_b, low_a
        });
    }
    return out;
}

// A song (.sq) played over and over: the loop marks the game's own looping songs carry (controllers 99, 6 and 38) put
// before its first event and after its last, the opening playing this one once. Its chunks' sizes are @0x1C and @0x38,
// its events @kEvents.
Bytes Looped(std::span<const unsigned char> song) {
    constexpr std::size_t                   kWholeSize = 0x1C, kMidiSize = 0x38, kMidi = 0x30, kEvents = 0x4A;
    constexpr std::array<unsigned char, 7>  kStart = {0x00, 0xB0, 0x63, 0x00, 0x00, 0x06, 0x00};
    constexpr std::array<unsigned char, 10> kAgain = {0xB0, 0x63, 0x01, 0x00, 0x06, 0x00, 0x00, 0x26, 0x00, 0x00};
    constexpr std::array<unsigned char, 3>  kEnd = {0xFF, 0x2F, 0x00};
    auto                                    end = std::ranges::find_end(song, kEnd);
    if (song.size() < kEvents || end.empty() || Get32(song, kWholeSize) != song.size() || Get32(song, kMidiSize) != song.size() - kMidi) {
        Bad("the opening's song is not as it was");
    }
    Bytes out(song.begin(), end.begin());
    out.insert(out.end(), kAgain.begin(), kAgain.end());
    out.insert(out.end(), kEnd.begin(), kEnd.end());
    out.insert(out.begin() + kEvents, kStart.begin(), kStart.end());
    out.resize((out.size() + 0xF) & ~std::size_t{0xF}, 0xFF);
    Set32(out, kWholeSize, static_cast<std::uint32_t>(out.size()));
    Set32(out, kMidiSize, static_cast<std::uint32_t>(out.size() - kMidi));
    return out;
}

// The music: the opening's set o01a, its instruments and its one song, as the game's numbered sets are packed.
Bytes BuildMusic(const std::vector<Bytes> &s) {
    const ChrPack          opening = ChrPack::Parse(s[0]);
    const std::string      name = std::format("bgm{}", kShrineMusic);
    std::vector<ChrRecord> records;
    for (const char *part : {"o01a_a.hd", "o01a_a.bd"}) {
        records.push_back(opening.Require(part));
    }
    records.push_back(ChrRecord::Make("o01a_a.sq", Looped(opening.Require("o01a_a.sq").Payload())));
    records.push_back(ChrRecord::Make(name + ".txt", ToBytes("o01a_a.hd\r\no01a_a.sq\r\n")));
    records.push_back(ChrRecord::Make(name + ".cfg", ToBytes("REVERBE 4,80\r\n")));
    return ChrPack::Build(std::move(records));
}

// ---- The scene: its parts, what moves and burns on them, and the mapinfo and pictures they are shown by.

// The parts, in the mapinfo's order: the room, the scaffold, the exit (kExitPart), the torches in two (a part carries 24
// effects), the water and the mist.
constexpr std::array<const char *, 7> kParts = {"s52g01", "s52k01", "s52o01", "s52f01", "s52f02", "s52w01", "s52e01"};

// Event functions (EPARTS_FUNC_DATA).
enum EventKind : std::uint32_t {
    kTorch = 3,
    kTurning = 6,
    kSmallFire = 12,
    kChest = 17,
    kScript = 18,
    kLadderFoot = 19,
    kLadderHead = 20
};

using Point = std::array<float, 3>;

struct EventValues {
    std::string_view     frame = "null";
    float                turn = 0.0f; // about its upright axis, radians: 0 faces +z
    Point                size = {1.0f, 1.0f, 1.0f};
    std::array<float, 4> values{};
    std::uint32_t        link = 0;
    std::uint32_t        flag = 0; // the map flag that ends it once set; none for 0
};

Bytes Event(EventKind kind, const Point &at, const EventValues &with = {}) {
    Bytes event(0xC0, 0);
    Set32(event, 0x10, kind);
    SetF32(event, 0x1C, 24.0f); // from hour 0 to 24
    Set32(event, 0x20, with.link);
    Set32(event, 0x24, with.flag);
    Set32(event, 0x28, 1); // the flag clear at first
    std::ranges::copy(with.frame, event.begin() + 0x30);
    for (std::size_t k = 0; k < 3; k++) {
        SetF32(event, 0x40 + k * 4, at[k]);
        SetF32(event, 0x60 + k * 4, with.size[k]);
        SetF32(event, 0x80 + k * 0x14, 1.0f);
        SetF32(event, 0xB0 + k * 4, at[k]);
    }
    SetF32(event, 0x4C, 1.0f);
    SetF32(event, 0x54, with.turn);
    SetF32(event, 0xBC, 1.0f);
    for (std::size_t k = 0; k < 4; k++) {
        SetF32(event, 0x70 + k * 4, with.values[k]);
    }
    return event;
}

// A frame turning about its upright axis, degrees a frame.
Bytes Turning(std::string_view frame, float degrees) {
    return Event(kTurning, {
                               0.0f, 0.0f, 0.0f
    },
                 {.frame = frame, .size = {0.0f, degrees, 0.0f}});
}

Bytes Joined(std::initializer_list<Bytes> parts) {
    Bytes out;
    for (const Bytes &part : parts) {
        out.insert(out.end(), part.begin(), part.end());
    }
    return out;
}

// The opening's torches: opinfo.cfg's FIRE lines, in tens of units.
std::vector<Point> Torches(std::span<const unsigned char> opening) {
    std::vector<Point> out;
    const std::string  text = ToText(opening);
    for (std::size_t at = 0; at < text.size();) {
        const std::size_t end = std::min(text.find('\n', at), text.size());
        std::string       line = text.substr(at, end - at);
        at = end + 1;
        std::ranges::replace(line, ',', ' ');
        std::ranges::replace(line, '\t', ' ');
        std::istringstream words(line);
        words.imbue(std::locale::classic());
        std::string word;
        Point       point{};
        if (words >> word && word == "FIRE" && words >> point[0] >> point[1] >> point[2]) {
            out.push_back({point[0] * 10.0f, point[1] * 10.0f, point[2] * 10.0f});
        }
    }
    if (out.empty()) {
        Bad("the opening has no torches");
    }
    return out;
}

// What the scene's build reads, in its sources' order.
enum SceneSource : std::size_t {
    kRoomModel,
    kMatataki,
    kMuskaLacka,
    kGallery,
    kPartTemplate,
    kRoomWater,
    kRoomMist,
    kOpening
};

const std::vector<std::string> kSceneSources = {"opdat/dungeon/i01h12.mds", "gedit/e02/scene.scn", "gedit/e04/scene.scn", "dun/mpd_pack/d06main_a.mpd",
                                                "gedit/s04/scene.scn", "opdat/dungeon/i01h12_w.mds", "opdat/dungeon/i01h12e1.mds", "opdat/opinfo.cfg"};

shrine::Sources ModelSources(const std::vector<Bytes> &s) {
    return {.room = s[kRoomModel], .matataki = s[kMatataki], .muska_lacka = s[kMuskaLacka], .gallery = s[kGallery]};
}

Bytes BuildScene(const std::vector<Bytes> &s) {
    const shrine::Sources sources = ModelSources(s);
    const Bytes           header = scene::PartHeader(s[kPartTemplate], "s04a01");
    const shrine::Ground  ground = shrine::SolidGround();

    // The chest stands by the ladder's foot, its back to the scaffold.
    // Far enough out for the camera of its opening to swing round between it and the scaffold.
    constexpr Point kChestAt = {10.0f, 0.0f, -85.0f};
    constexpr float kOffLadder = 7.0f, kClimb = 9.0f; // the climber stands kOffLadder before and behind it
    const Point     foot = {shrine::kLadderX, 0.0f, shrine::kLadderZ - kOffLadder}, head = {shrine::kLadderX, kShrineDeck, shrine::kLadderZ + kOffLadder};
    Bytes           scaffold = Joined({
        Event(kLadderFoot, foot, {.frame = shrine::kLadderFrame, .values = {0.0f, kClimb}, .link = 1}
          ),
        Event(kLadderHead, head, {.frame = shrine::kLadderFrame, .values = {0.0f, kClimb}, .link = 1}
          ),
        Event(kChest, kChestAt, {.turn = std::numbers::pi_v<float>, .values = {static_cast<float>(kClockHands), 1.0f}, .flag = kChestFlag}
          ),
        Event(kScript, {6.0f, kShrineDeck, -55.0f},
                        {.size = {9.0f, 9.0f, 9.0f}, .values = {static_cast<float>(kShrineSignLabel)}}
          ),
    });
    for (const Point &flame : shrine::kScaffoldFlames) {
        scaffold = Joined({scaffold, Event(kSmallFire, flame)});
    }

    const auto [x, y, z] = shrine::kExitAt;
    const Bytes exit = Joined({
        Event(kTorch, {x - 40.0f, y + 37.0f, z + 40.0f}
         ),
        Event(kTorch, {x + 40.0f, y + 37.0f, z + 40.0f}
         ),
        Event(kScript, {x, y + 8.0f, z + 14.0f},
              {.size = {12.0f, 12.0f, 12.0f}, .values = {static_cast<float>(kShrineExitLabel)}}
         ),
    });

    std::array<Bytes, 2>     fires;
    const std::vector<Point> torches = Torches(s[kOpening]);
    for (std::size_t i = 0; i < torches.size(); i++) {
        Bytes &half = fires[i * 2 / torches.size()];
        half = Joined({half, Event(kTorch, torches[i])});
    }
    const Bytes nothing = LayOutMds(s[kRoomModel], {FrameRecord(0, "null", -1)}, {std::nullopt});

    const std::array<Bytes, kParts.size()> models = {shrine::Room(sources), shrine::Scaffold(sources).mds, shrine::FloorExit(sources).mds, nothing, nothing,
                                                     s[kRoomWater], s[kRoomMist]};
    const std::array<Bytes, kParts.size()> events = {
        Joined({Turning("ekitai1__c", -0.05f), Turning("ekitai2__cz", 0.1f), Turning("ekitai3__cz", -0.15f)}),
        scaffold,
        exit,
        fires[0],
        fires[1],
        Bytes{},
        Joined({Turning("i01h12__cza01", 0.5f), Turning("i01h12m__cza01", -1.0f), Turning("i01h12h__cza01", 1.0f)}),
    };
    Bytes out(0x10 + 0x30 * 16, 0); // the directory, with room to spare
    std::ranges::copy(std::string_view("SCN"), out.begin());
    for (std::size_t i = 0; i < kParts.size(); i++) {
        const bool room = i == 0;
        out = scene::AppendPart(out, kParts[i], header, models[i], events[i], room ? scene::TriangleCollision("s52g01_a", ground.player) : Bytes{}, false,
                                room ? scene::TriangleCollision("s52g01_c", ground.camera) : Bytes{});
    }
    return out;
}

// The light is the opening's own (opinfo.cfg).
Bytes BuildMapinfo(const std::vector<Bytes> &) {
    std::string cfg = "\tSOUND_SET 40\n\tTIME_STOP\n\tLIGHT_NO 1\n\tAMBIENT\t22, 22, 12\n"
                      "\tLIGHT_C\t-0.562, -0.4, -1.278, 147, 113, 153, 1\n"
                      "\tLIGHT_C\t-1.214, -0.987, 1.112, 22, 22, 51, 2\n"
                      "\tLIGHT_C\t-0.214, 0.5, 1, 50, 30, 70, 3\n"
                      "\tFOG\t280, 2000, 15, 5, 25, 0, 255\n\tBG_COL\t0, 0, 0,\n\tBG_COL2\t0, 0, 0,\n";
    cfg += std::format("\tCD\t\"gedit/{}/img/\"\n", kShrineCode);
    for (const char *bank : kBanks) {
        cfg += std::format("\tGRD_IMG\t\"{}\",0\n", bank);
    }
    cfg += std::format("\tFIRE_IMG\t\"{}\",0\n\tCD\t\"gedit/{}/mds/\"\n", kFireBank, kShrineCode);
    for (const char *part : kParts) {
        cfg += std::format("\tGROUND\t\"{}\",\n", part);
        for (int model = 0; model < 7; model++) {
            cfg += "\t\t\"\",\n";
        }
        cfg += "\t\t0,\t0,\t0,\n\t\t0,\t0,\t0\n\n";
    }
    return ToBytes(cfg);
}

// The pictures: the room's two banks, the torches' as the throne room has them, and the scaffold's and exit's, those off
// the towns' banks and those off the dungeon's, which the GS reads in different orders (ImgBank).
std::vector<ChrRecord> Pictures(const shrine::Sources &sources, std::span<const unsigned char> room_pack, std::span<const unsigned char> lacka_pack) {
    std::set<std::string>  wanted = shrine::Scaffold(sources).pictures;
    const ChrPack          room = ChrPack::Parse(room_pack);
    std::vector<ChrRecord> records;
    std::array<ImgBank, 2> banks;
    banks[0].magic = {'I', 'M', 'G', 0};
    banks[1].magic = {'I', 'M', '2', 0};
    wanted.merge(shrine::FloorExit(sources).pictures);
    wanted.insert(shrine::kChestPicture);
    for (const char *name : {kBanks[0], kBanks[1]}) {
        const ChrRecord &record = room.Require(name);
        for (const auto &[picture, tim] : ImgBank::Parse(record.Payload()).entries) {
            wanted.erase(picture);
        }
        records.push_back(record);
    }
    for (std::span<const unsigned char> file : {lacka_pack, sources.gallery}) {
        for (std::size_t at = 0; at + 0x10 < file.size(); at += 0x10) {
            if (file[at] != 'I' || file[at + 1] != 'M' || (file[at + 2] != 'G' && file[at + 2] != '2') || file[at + 3] != 0) {
                continue;
            }
            const std::size_t count = Get32(file, at + 4);
            for (std::size_t i = 0; i < count && at + 0x40 + i * 0x30 <= file.size(); i++) {
                const std::string name = NameAt(file, at + 0x10 + i * 0x30, 0x20);
                const std::size_t tim = at + Get32(file, at + 0x30 + i * 0x30);
                if (wanted.contains(name) && tim + 0x20 < file.size() && ToText(file.subspan(tim, 4)) == "TIM2") {
                    std::span<const unsigned char> picture = Slice(file, tim, tim8::kPicture + Get32(file, tim + tim8::kPicture), "a picture");
                    banks[file[at + 2] == '2' ? 1 : 0].entries.emplace_back(name, Bytes(picture.begin(), picture.end()));
                    wanted.erase(name);
                }
            }
        }
    }
    if (!wanted.empty()) {
        Bad(std::format("the disc has no picture {}", *wanted.begin()));
    }
    for (std::size_t i = 0; i < banks.size(); i++) {
        records.push_back(ChrRecord::Make(kBanks[2 + i], banks[i].Build()));
    }
    return records;
}

Bytes BuildPictures(const std::vector<Bytes> &s) {
    constexpr std::size_t  kRoomPack = 4, kLackaPack = 5;
    std::vector<ChrRecord> records = Pictures(ModelSources(s), s[kRoomPack], s[kLackaPack]);
    records.push_back(ChrPack::Parse(s[kGallery]).Require(kFireBank));
    return ChrPack::Build(std::move(records));
}

// ---- The room as a dungeon floor, for its miniboss: the same models on the same ground, as the disc's boss rooms are laid
// (d06boss). A part shows at most kPartFires fires, so the torches past them stand on parts of their own with nothing to
// draw.

constexpr const char *kNothing = "srnnul.mds", *kFloorGround = "srn_a.mds", *kFloorView = "srn_v.mds";
// The room, the scaffold, the exit, the water and the mist.
constexpr std::array<const char *, 5> kFloorModels = {"srn01.mds", "srn02.mds", "srn03.mds", "srn04.mds", "srn05.mds"};

enum FloorSource : std::size_t {
    kFloorRoomPack = 8,
    kFloorLackaPack,
    kFloorBossPack
};

Bytes BuildFloorPack(const std::vector<Bytes> &s) {
    const shrine::Sources      sources = ModelSources(s);
    const shrine::Ground       ground = shrine::SolidGround();
    const std::array<Bytes, 5> models = {shrine::Room(sources), shrine::Scaffold(sources).mds, shrine::FloorExit(sources).mds, s[kRoomWater], s[kRoomMist]};
    std::vector<ChrRecord>     records = Pictures(sources, s[kFloorRoomPack], s[kFloorLackaPack]);
    records.push_back(ChrPack::Parse(s[kGallery]).Require(kFireBank));
    for (std::size_t i = 0; i < models.size(); i++) {
        records.push_back(ChrRecord::Make(kFloorModels[i], models[i]));
    }
    records.push_back(ChrRecord::Make(kNothing, LayOutMds(s[kRoomModel], {FrameRecord(0, "null", -1)}, {std::nullopt})));
    records.push_back(ChrRecord::Make(kFloorGround, scene::TriangleCollision("srn_a", ground.player)));
    records.push_back(ChrRecord::Make(kFloorView, scene::TriangleCollision("srn_v", ground.camera)));
    // What every dungeon room carries: its chests and the signs over things to take.
    for (const ChrRecord &record : ChrPack::Parse(s[kFloorBossPack]).records) {
        if (!record.name.starts_with("d06b01")) {
            records.push_back(record);
        }
    }
    return ChrPack::Build(std::move(records));
}

Bytes BuildFloorCfg(const std::vector<Bytes> &s) {
    constexpr std::size_t kPartFires = 6;
    constexpr float       kTens = 10.0f; // a fire's place is in tens of units
    std::string           cfg = "\tDebugFlag ON\n\tSET_PATH \"dun/d06/floor_boss/\"\n"
                                "\tAMBIENT 22, 22, 12\n"
                                "\tLIGHT_C -0.562, -0.4, -1.278, 147, 113, 153, 1\n"
                                "\tLIGHT_C -1.214, -0.987, 1.112, 22, 22, 51, 2\n"
                                "\tLIGHT_C -0.214, 0.5, 1, 50, 30, 70, 3\n"
                                "\tFOG 280, 2000, 15, 5, 25, 0, 255\n\tBG_COL 0, 0, 0\n";
    cfg += std::format("\tFIRE_IMG \"{}\"\n", kFireBank);
    for (const char *bank : kBanks) {
        cfg += std::format("\tGRD_IMG \"{}\",0\n", bank);
    }
    std::vector<Point> torches = Torches(s[0]);
    for (float side : {-40.0f, 40.0f}) {
        torches.push_back({shrine::kExitAt[0] + side, shrine::kExitAt[1] + 37.0f, shrine::kExitAt[2] + 40.0f});
    }
    auto fires = [&](std::size_t from) {
        for (std::size_t i = from; i < std::min(from + kPartFires, torches.size()); i++) {
            cfg += std::format("\t PT_FIRE {:.3f}, {:.3f}, {:.3f}\n", torches[i][0] / kTens, torches[i][1] / kTens, torches[i][2] / kTens);
        }
    };
    cfg += "\tDEF_PATS\n";
    for (std::size_t i = 0; i < kFloorModels.size(); i++) {
        cfg += std::format("\t PT_BASE \"{}\",0,0,0,0,0\n", kFloorModels[i]);
        if (i == 0) {
            cfg += "\t PT_ROT \"ekitai1__c\",0,0,0,0,-0.05,0\n\t PT_ROT \"ekitai2__cz\",0,0,0,0,0.1,0\n\t PT_ROT \"ekitai3__cz\",0,0,0,0,-0.15,0\n";
        } else if (i == 4) {
            cfg += "\t PT_ROT \"i01h12__cza01\",0,0,0,0,0.5,0\n\t PT_ROT \"i01h12m__cza01\",0,0,0,0,-1,0\n\t PT_ROT \"i01h12h__cza01\",0,0,0,0,1,0\n";
        }
    }
    cfg += std::format("\t PT_COLS \"{}\",0\n\t PT_CAM \"{}\",0\n", kFloorGround, kFloorView);
    fires(0);
    cfg += "\tDEF_ENDS\n";
    for (std::size_t from = kPartFires; from < torches.size(); from += kPartFires) {
        cfg += std::format("\tDEF_PATS\n\t PT_BASE \"{}\",0,0,0,0,0\n", kNothing);
        fires(from);
        cfg += "\tDEF_ENDS\n";
    }
    // Its reader takes only lines that end as the disc's do.
    for (std::size_t at = cfg.find('\n'); at != std::string::npos; at = cfg.find('\n', at + 2)) {
        cfg.insert(at, 1, '\r');
    }
    return ToBytes(cfg);
}

// Floor 18 entered with its miniboss unbeaten: the dungeon's room in place of its random floor, the party inside the door.
stb::Writer FloorRoom() {
    enum : int {
        kGoDungeon = 1050,
        kSetDungeonMap = 1051,
        kLoadDungeonMap = 1052,
        kBuildMap = 1054,
        kCleanMonsterScript = 1066,
        kAllDraw = 1072
    };

    stb::Writer w;
    w.PushInt(kSetDungeonMap);
    w.PushString(kShrineFloorMap);
    w.PushInt(2); // a room of its own, not a random floor
    w.Ext(3);
    auto frames = [&w] {
        for (int i = 0; i < 3; i++) {
            w.Yield();
        }
    };
    Command(w, kAllDraw, {0});
    frames();
    Command(w, kLoadDungeonMap);
    frames();
    Command(w, kAllDraw, {1});
    Command(w, kBuildMap);
    Command(w, static_cast<int>(kShrineHordeCommand));
    Command(w, kCleanMonsterScript, {kShrineWonLabel});
    Command(w, kLoadBgm, {kShrineMusic});
    WaitFor(w, kLoadSndSync, false);
    Command(w, kPlayBgm, {0});
    WorldCoordinates(w);
    DuelScene(w);
    FloatCommand(w, kSetNpcPos, -1, {0.0f, 0.0f, kDuelZ});
    FloatCommand(w, kSetNpcRot, -1, {0.0f, std::numbers::pi_v<float>, 0.0f});
    Command(w, kSetNpcMotion, {-1, 0});
    w.PushInt(kResetCameraAngle);
    w.PushFloat(std::numbers::pi_v<float>);
    w.Ext(2);
    Command(w, kFadeIn, {30});
    Command(w, kGoDungeon);
    w.Yield();
    End(w);
    return w;
}

// The horde beaten: out to the shrine as it is from then on.
stb::Writer HordeBeaten() {
    constexpr int kFadeSteps = 60;
    stb::Writer   w;
    Command(w, static_cast<int>(kShrineWonCommand));
    Command(w, kFadeOut, {kFadeSteps});
    WaitFor(w, kCheckFade, true);
    Command(w, kMapJump, {kShrineMap + 1});
    w.Yield();
    w.Yield();
    End(w);
    return w;
}

// Picture name off any bank of a file.
Bytes PictureOf(std::span<const unsigned char> file, std::string_view name) {
    for (std::size_t at = 0; at + 0x40 < file.size(); at += 0x10) {
        if (file[at] != 'I' || file[at + 1] != 'M' || file[at + 2] != 'G' || file[at + 3] != 0) {
            continue;
        }
        const std::size_t count = Get32(file, at + 4);
        for (std::size_t i = 0; i < count && at + 0x40 + i * 0x30 <= file.size(); i++) {
            if (const std::size_t tim = at + Get32(file, at + 0x30 + i * 0x30); NameAt(file, at + 0x10 + i * 0x30, 0x20) == name) {
                const auto picture = Slice(file, tim, tim8::kPicture + Get32(file, tim + tim8::kPicture), "a picture");
                return Bytes(picture.begin(), picture.end());
            }
        }
    }
    Bad(std::format("the disc has no picture {}", name));
}

// The chest's pack (kShrineChestPack).
Bytes BuildChest(const std::vector<Bytes> &s) {
    constexpr std::size_t  kBossPack = 4, kPartyPack = 5, kLightPictures = 6;
    const ChrPack          boss = ChrPack::Parse(s[kBossPack]), party = ChrPack::Parse(s[kPartyPack]);
    std::vector<ChrRecord> records = {ChrRecord::Make(kShrineChestModel, shrine::Chest(ModelSources(s)))};
    for (const char *name : {"d01i02m.mds", "d01i02m.mot"}) {
        records.push_back(boss.Require(name));
    }
    for (const char *name : {"igetfx.mds", "igetfx.mot"}) {
        records.push_back(party.Require(name));
    }
    ImgBank lights{
        .magic = {'I', 'M', 'G', 0},
        .entries = {}
    };
    for (const char *name : {"itemt01", "iteme01", "iteme02"}) {
        lights.entries.emplace_back(name, PictureOf(s[kLightPictures], name));
    }
    records.push_back(ChrRecord::Make(kShrineChestLights, lights.Build()));
    return ChrPack::Build(std::move(records));
}

// A message file with no messages.
Bytes EmptyMessages() {
    return Bytes(64, 0);
}

// The event messages: Norune's fishing menus and the clock's. A disc without a language's Gallery of Time messages (the
// European one lacks US English's) has the British ones.
Bytes BuildEventMessages(const DiscReader &read, int language) {
    constexpr std::uint16_t kLineEnd = 0xFF00;
    constexpr const char   *kGalleryMessages = "dun/script/d06/d06_{}.mes";
    Bytes                   gallery;
    try {
        gallery = read(std::vformat(kGalleryMessages, std::make_format_args(language)));
    } catch (const std::exception &) {
        gallery = read("dun/script/d06/d06_2.mes");
    }
    mes::Words no_hands = mes::Extract(gallery, kGalleryNoHandsMessage);
    if (auto hint = std::ranges::find(no_hands.rbegin(), no_hands.rend(), kLineEnd); hint != no_hands.rend()) {
        no_hands.erase(std::prev(hint.base()), no_hands.end());
        no_hands.push_back(mes::kEnd);
    }
    return mes::Append(WithFishingMenus(read(std::format("gedit/e01/e01_{}.mes", language)), EmptyMessages()),
                       {
                           {kNoClockHandsMessage, no_hands},
                           {kClockHandsMessage, mes::Extract(gallery, kGalleryHandsMessage)},
                           {kTouchClockMessage, mes::Extract(gallery, kGalleryTouchMessage)}
    });
}

} // namespace

Bytes ShrineScript(std::span<const unsigned char> any_town_script) {
    const Bytes       fishing = AddFishingScripts(EmptyScript(any_town_script), TownFishingSpots(kShrineMap));
    const std::size_t menu = stb::RequireLabel(fishing, kFishingMenuLabel, "the shrine's script") - stb::CodeBase(fishing);
    stb::Appender     appender(fishing);
    appender.Add(kArrivalLabel, Arrival());
    appender.Add(static_cast<std::uint32_t>(kShrineExitLabel), FloorExit(menu));
    appender.Add(static_cast<std::uint32_t>(kShrineChestLabel), ChestScene());
    return appender.Build();
}

Bytes WithShrineFloor(std::span<const unsigned char> gallery_script) {
    constexpr std::uint32_t kFloorLabel = 100;
    constexpr std::size_t   kFloorLocal = 0;
    // What label 100 runs once it knows the floor, a marker first; and floor 25's way out: _FADE_OUT(3), a wait for it,
    // _MAP_JUMP(15 + 11), two yields.
    constexpr std::array<std::array<std::uint32_t, 3>, 5> kKnown = {
        {{stb::kMarker, 1, 0}, {stb::kLoadAddress, 3, 1}, {stb::kPushConst, 1, 1}, {stb::kStore, 0, 0}, {stb::kPop, 0, 0}}
    };
    constexpr std::array<std::array<std::uint32_t, 3>, 4> kJumpOut = {
        {{stb::kPushConst, 1, 15}, {stb::kPushConst, 1, 15}, {stb::kPushConst, 1, 11}, {stb::kAdd, 0, 0}}
    };
    constexpr std::size_t kOutBefore = 5, kOutCells = 12, kOutMap = 2;

    Bytes             script(gallery_script.begin(), gallery_script.end());
    const std::size_t base = stb::CodeBase(script), start = stb::RequireLabel(script, kFloorLabel, "the Gallery of Time's script") + stb::kFunctionHeader;
    auto              find = [&](const auto &cells, const char *what) {
        for (std::size_t at = start; at + cells.size() * stb::kCell <= script.size(); at += stb::kCell) {
            bool same = true;
            for (std::size_t i = 0; same && i < cells.size(); i++) {
                for (std::size_t k = 0; same && k < 3; k++) {
                    same = Get32(script, at + i * stb::kCell + k * 4) == cells[i][k];
                }
            }
            if (same) {
                return at;
            }
        }
        Bad(std::format("the Gallery of Time's script has no {}", what));
    };
    const std::size_t known = find(kKnown, "floor step"), out = find(kJumpOut, "way out") - kOutBefore * stb::kCell;
    Bytes             leave(script.begin() + static_cast<std::ptrdiff_t>(out), script.begin() + static_cast<std::ptrdiff_t>(out + kOutCells * stb::kCell));
    Set32(leave, (kOutBefore + kOutMap) * stb::kCell + 8, static_cast<std::uint32_t>(kShrineMap + 1 - 15));

    // The room's function, then the step: on this floor, out to the shrine once its miniboss is beaten, else the room.
    PadTo16(script);
    const std::size_t room = script.size();
    const Bytes       laid = FloorRoom().Lay(room, base);
    script.insert(script.end(), laid.begin(), laid.end());
    PadTo16(script);

    constexpr std::uint32_t kBeatenLocal = 5; // label 100's last, which nothing has used yet
    const std::size_t       added = script.size();
    Bytes                   step;
    auto                    here = [&](std::size_t cell) { return static_cast<std::uint32_t>(added + cell * stb::kCell - base); };
    const std::size_t       leave_cells = leave.size() / stb::kCell;
    constexpr std::size_t   kLeaveAt = 13;
    const std::size_t       back = kLeaveAt + leave_cells + 2;
    stb::AppendCell(step, stb::kLoad, kFloorLocal, stb::kIntLocal);
    stb::AppendCell(step, stb::kPushConst, stb::kInt, static_cast<std::uint32_t>(kShrineFloor));
    stb::AppendCell(step, stb::kCompare, stb::kEqual);
    stb::AppendCell(step, stb::kJumpFalse, here(back));
    stb::AppendCell(step, stb::kPushConst, stb::kInt, kShrineBeatenCommand);
    stb::AppendCell(step, stb::kLoadAddress, kBeatenLocal, stb::kIntLocal);
    stb::AppendCell(step, stb::kExt, 2);
    stb::AppendCell(step, stb::kLoad, kBeatenLocal, stb::kIntLocal);
    stb::AppendCell(step, stb::kJumpTrue, here(kLeaveAt));
    stb::AppendCell(step, stb::kCall, 0, static_cast<std::uint32_t>(room - base));
    stb::AppendCell(step, stb::kPop);
    stb::AppendCell(step, stb::kPushConst, stb::kInt, 0);
    stb::AppendCell(step, stb::kReturn);
    step.insert(step.end(), leave.begin(), leave.end());
    stb::AppendCell(step, stb::kPushConst, stb::kInt, 0);
    stb::AppendCell(step, stb::kReturn);
    stb::AppendCell(step, stb::kJump, static_cast<std::uint32_t>(known + stb::kCell - base));
    script.insert(script.end(), step.begin(), step.end());
    PadTo16(script);
    stb::SetCell(script, known, stb::kJump, static_cast<std::uint32_t>(added - base));
    stb::Appender appender(script);
    appender.Add(static_cast<std::uint32_t>(kShrineWonLabel), HordeBeaten());
    return appender.Build();
}

std::vector<DataBuild> DarkShrineBuilds() {
    using Files = const std::vector<Bytes> &;
    std::vector<DataBuild>   builds;
    const std::string        folder = std::format("{}gedit/{}/", std::string(kRebuiltDiscFolder), kShrineCode);
    const FishingSpot       &spot = *FishingSpotOfMap(kShrineMap);
    std::vector<std::string> picture_sources(kSceneSources.begin(), kSceneSources.begin() + 4);
    picture_sources.insert(picture_sources.end(), {"opdat/dungeon/dungeon.pim", "gedit/e04/img.pak"});
    builds.push_back(DataBuild::FromSources("scene", folder + "scene.scn", kSceneSources, BuildScene));
    builds.push_back(DataBuild::FromSources("pictures", folder + "img.pak", picture_sources, BuildPictures));
    builds.push_back(DataBuild::FromSources("music", std::format("{}sound/bgm/bgm{}.snd", std::string(kRebuiltDiscFolder), kShrineMusic), {"opdat/dungeon/dungeon.pak"}, BuildMusic));
    std::vector<std::string> chest_sources(kSceneSources.begin(), kSceneSources.begin() + 4);
    chest_sources.insert(chest_sources.end(), {"dun/mpd_pack/d06boss.mpd", "dun/pack/maindat.pac", "dun/pack/teximg_e.pac"});
    builds.push_back(DataBuild::FromSources("chest", kShrineChestPack, chest_sources, BuildChest));
    builds.push_back(DataBuild::FromSources("mapinfo", folder + "mapinfo.cfg", {}, BuildMapinfo));
    builds.push_back(DataBuild::FromSources("event script", folder + "event.stb", {"gedit/s51/event.stb"}, [](Files s) { return ShrineScript(s[0]); }));
    builds.push_back(DataBuild::FromSources("floor", std::string(kRebuiltDiscFolder) + "dun/script/d06/event.stb", {"dun/script/d06/event.stb"},
                                            [](Files s) { return WithShrineFloor(s[0]); }));
    builds.push_back(DataBuild::FromSources("duel", std::format("{}{}{}", kRebuiltDiscFolder, kDuelFolder, kDuelPack), DuelSources(), BuildDuel));
    std::vector<std::string> floor_sources = kSceneSources;
    floor_sources.insert(floor_sources.end(), {"opdat/dungeon/dungeon.pim", "gedit/e04/img.pak", "dun/mpd_pack/d06boss.mpd"});
    builds.push_back(DataBuild::FromSources("floor room", std::format("{}dun/mpd_pack/{}.mpd", std::string(kRebuiltDiscFolder), kShrineFloorMap), floor_sources, BuildFloorPack));
    builds.push_back(DataBuild::FromSources("floor layout", std::format("{}dun/{}.cfg", std::string(kRebuiltDiscFolder), kShrineFloorMap), {"opdat/opinfo.cfg"}, BuildFloorCfg));
    builds.push_back(DataBuild::FromSources("fishing collision", FishingCollisionPath(spot), {},
                                            [&spot](Files) { return FishingCollisionFile(kShrineMap, UrnCollision(spot)); }));
    for (int language = 1; language <= 6; language++) {
        builds.push_back(DataBuild::FromSources(std::format("talk messages {}", language), std::format("{}{}talk_{}.mes", folder, kShrineCode, language),
                                                {std::format("gedit/e01/e01talk_{}.mes", language)}, [](Files s) { return WithFishingTalk(s[0], EmptyMessages()); }));
        builds.push_back({.name = std::format("event messages {}", language), .target = std::format("{}{}_{}.mes", folder, kShrineCode, language), .sources = {std::format("gedit/e01/e01_{}.mes", language)}, .build = [language](const DiscReader &read) { return BuildEventMessages(read, language); }});
    }
    return builds;
}

} // namespace expanded
