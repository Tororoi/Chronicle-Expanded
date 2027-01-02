#include "expanded/town/shrine_chest.hpp"

#include <libvu0.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <numbers>
#include <optional>
#include <vector>

#include "btmisc.hpp"
#include "camerafollow.hpp"
#include "character.hpp"
#include "data/data_read.hpp"
#include "dataalloc.hpp"
#include "dataread.hpp"
#include "dun/gameloop.hpp"
#include "edit.hpp"
#include "editloop.hpp"
#include "editloop3.hpp"
#include "expanded/data/dark_shrine.hpp"
#include "expanded/town/ally.hpp"
#include "expanded/town/shrine_exit.hpp"
#include "framevu1.hpp"
#include "gamepad.hpp"
#include "mds.hpp"
#include "mglib.hpp"
#include "motionmodel.hpp"
#include "snd.hpp"
#include "texture.hpp"

namespace expanded {

namespace {

// The dungeons' scene (BtGetTreasureboxSmall_Loop): its motions' frames, at half a frame a step: the lid's sound, the item's
// growth and the pose held; its special sound; the party's two motions; the item over the chest.
constexpr float kFirstFrame = 10.0f, kLidSound = 19.0f, kGrowFrom = 50.0f, kGrowTo = 55.0f, kHeld = 79.0f;
constexpr int   kFanfare = 2, kOpenMotion = 0x2A, kHoldMotion = 0x2B;
constexpr float kItemHeight = 13.0f, kItemBob = 0.5f, kItemTurn = 0.10471976f;
constexpr int   kMessageFrames = 40;
// A dungeon's opened chest: its lid's tilt, and how far before it the party stands.
constexpr float kLidOpen = -std::numbers::pi_v<float> / 6.0f, kStepBack = 10.0f;
// Event texture blocks (EdEventFinish's 45 to 49): the light's pictures and the item's.
constexpr int kLightBlock = 48, kItemBlock = 49;
constexpr int kArenaQuads = 0x20000;

// The party's poses, in the order of the allies.
constexpr std::array<const char *, 6> kPoses = {"dun/mainchara/c01d_ex00.chr", "dun/mainchara/c04b_ex00.chr", "dun/mainchara/c06b_ex00.chr",
                                                "dun/mainchara/c05a_ex00.chr", "dun/mainchara/c10b_ex00.chr", "dun/mainchara/c18a_ex00.chr"};

enum class Step {
    kNone,
    kLoad,
    kOpening,
    kHeld,
    kOpen // over: the chest stands open
};

struct Scene {
    Step                         step = Step::kNone;
    int                          item = 0, count = 1;
    sceVu0FVECTOR                at{};
    float                        turn = 0.0f;
    std::vector<std::uint8_t>    models, pose, item_model, item_picture;
    std::vector<u_long128>       memory;
    CDataAlloc2<1>               arena;
    CMotionModel                 chest{}, light{};
    CFrameVu1                   *shown = nullptr;
    bool                         sounded = false;
    float                        bob = 0.0f;
    std::optional<CCameraFollow> view; // the camera as the party left it
};

Scene       scene;
MOTION_INFO chest_motion = {.start = 10, .end = 80, .speed = 0.5f, .unk_0C = 0}, light_motion = chest_motion;

unsigned int *Pack(std::vector<std::uint8_t> &file) {
    return reinterpret_cast<unsigned int *>(file.data());
}

// A file read into bytes, for GetPackFile to look inside.
bool Read(const char *path, std::vector<std::uint8_t> &bytes) {
    if (!DataReadReadFile(path, bytes)) {
        return false;
    }
    DataReadTrackPack(bytes.data(), bytes.size());
    return true;
}

void Place(CFrame *frame) {
    frame->SetPosition(scene.at);
    frame->SetRotation(0.0f, scene.turn, 0.0f);
}

bool Load() {
    std::array<char, 64> model{}, picture{};
    BtGetItemNamePath(model.data(), picture.data(), scene.item);
    const int ally = std::clamp(TownAllyCurrent(), 0, static_cast<int>(kPoses.size()) - 1);
    if (!Read(kShrineChestPack, scene.models) || !Read(kPoses[static_cast<std::size_t>(ally)], scene.pose) ||
        !Read(model.data(), scene.item_model) || !Read(picture.data(), scene.item_picture)) {
        return false;
    }
    scene.memory.assign(kArenaQuads, u_long128{});
    scene.arena.base = reinterpret_cast<u_char *>(scene.memory.data());
    scene.arena.used = 0;
    scene.arena.limit = kArenaQuads;
    SetTempTexture(kLightBlock, reinterpret_cast<char *>(GetPackFile(Pack(scene.models), const_cast<char *>(kShrineChestLights), nullptr)));
    SetTempTexture(kItemBlock, reinterpret_cast<char *>(scene.item_picture.data()));
    scene.chest.LoadPack(Pack(scene.models), "d01i02m", &scene.arena, &scene.arena, &chest_motion, 0);
    scene.light.LoadPack(Pack(scene.models), "igetfx", &scene.arena, &scene.arena, &light_motion, 0);
    scene.shown = LoadMDSFile(Pack(scene.item_model), &scene.arena, 0, nullptr, nullptr);
    EdEventInfo.main_character->LoadPackData(Pack(scene.pose), const_cast<char *>("base2.cfg"), &scene.arena, &scene.arena);
    Place(scene.chest.frame);
    Place(scene.light.frame);
    scene.chest.motion.state.time = scene.light.motion.state.time = kFirstFrame;
    sceVu0FVECTOR over;
    sceVu0CopyVector(over, scene.at);
    over[1] += kItemHeight;
    scene.shown->SetPosition(over);
    scene.shown->SetScale(0.01f, 0.01f, 0.01f);
    SndSPSeLoad(kFanfare);
    scene.sounded = false;
    return true;
}

void ScaleItem(float scale) {
    scene.shown->SetScale(scale, scale, scale);
}

} // namespace

unsigned int *ShrineChestModel() {
    scene.step = Step::kNone;
    if (!InShrine() || !Read(kShrineChestPack, scene.models)) {
        return nullptr;
    }
    return GetPackFile(Pack(scene.models), const_cast<char *>(kShrineChestModel), nullptr);
}

bool ShrineChestPressed(const ED_EVENT_PARAM &param) {
    if (!InShrine()) {
        return false;
    }
    scene.item = param.point->side;
    scene.count = param.point->linked_value;
    std::ranges::copy(param.position, scene.at);
    scene.turn = param.rotation[1];
    scene.step = Step::kLoad;
    return true;
}

int ShrineChestStep() {
    CCharacter    *party = EdEventInfo.main_character;
    CCameraFollow *camera = EdEventInfo.camera;
    if (party == nullptr || camera == nullptr) {
        return 1;
    }
    switch (scene.step) {
        case Step::kLoad:
            if (!Load()) {
                EdGetItem(scene.item, scene.count, -1);
                scene.step = Step::kOpen;
                return 1;
            }
            party->SetPosition(scene.at);
            party->SetRotation(0.0f, scene.turn, 0.0f);
            party->SetMotion(kOpenMotion, 0);
            scene.view = *camera;
            camera->FollowOff();
            scene.step = Step::kOpening;
            [[fallthrough]];
        case Step::kOpening: {
            scene.chest.Step();
            scene.light.Step();
            const float time = scene.light.motion.state.time;
            if (!scene.sounded && time > kLidSound) {
                scene.sounded = true;
                SndSePlay(SE_BOX_OPEN, -1, 0);
                SndSPSePlay(kFanfare, -1);
            }
            if (time > kGrowFrom) {
                ScaleItem(std::clamp((time - kGrowFrom) / (kGrowTo - kGrowFrom), 0.01f, 1.0f));
            }
            if (time >= kHeld) {
                party->SetMotion(kHoldMotion, 0);
                EdItemGetMes(scene.item, scene.count, -1, kMessageFrames);
                scene.step = Step::kHeld;
            }
            break;
        }
        case Step::kHeld:
            if (GamePad.Down(PAD_CIRCLE | PAD_CROSS) != 0) {
                EdGetItem(scene.item, scene.count, -1);
                EdClearSystemMes();
                sceVu0FVECTOR before;
                sceVu0CopyVector(before, scene.at);
                before[0] += kStepBack * std::sin(scene.turn);
                before[2] += kStepBack * std::cos(scene.turn);
                party->DeleteExtendMotion();
                party->SetPosition(before);
                party->SetRotation(0.0f, scene.turn + std::numbers::pi_v<float>, 0.0f);
                party->SetMotion(0, 0);
                *camera = *scene.view;
                TexManager.DeleteTextureBlock(kLightBlock);
                TexManager.DeleteTextureBlock(kItemBlock);
                scene.step = Step::kOpen;
                return 1;
            }
            break;
        default:
            return 1;
    }
    setCameraPassData(static_cast<CFrameVu1 *>(scene.light.frame), camera, const_cast<char *>("cam"), const_cast<char *>("int"));
    return 0;
}

void ShrineChestDraw() {
    if (!InShrine() || scene.step == Step::kNone) {
        return;
    }
    if (scene.step == Step::kLoad || scene.step == Step::kOpen) {
        // Closed as it waits for its models; open once it has been opened.
        Place(TreasureCursorOpen);
        CFrame *lid = TreasureCursorOpen->SearchFrame(const_cast<char *>("top"));
        lid->SetRotType(2);
        lid->SetRotation(scene.step == Step::kOpen ? kLidOpen : 0.0f, 0.0f, 0.0f);
        MGDraw(TreasureCursorOpen);
        return;
    }
    scene.chest.Draw();
    TexManager.ReloadTexture(GetVif1Packet(), kLightBlock);
    scene.light.Draw();
    TexManager.ReloadTexture(GetVif1Packet(), kItemBlock);
    scene.bob += kItemTurn;
    sceVu0FVECTOR held, lift;
    sceVu0CopyVector(held, scene.shown->position);
    sceVu0CopyVector(lift, held);
    lift[1] += kItemBob * std::sin(scene.bob);
    scene.shown->SetPosition(lift);
    MGDraw(scene.shown);
    scene.shown->SetPosition(held);
}

} // namespace expanded
