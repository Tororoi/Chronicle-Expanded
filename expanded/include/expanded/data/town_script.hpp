#pragma once

// A town script's commands, and the steps the written ones share. Includes no game header, so dcdata can build with it.

#include <functional>
#include <initializer_list>

#include "expanded/data/stb.hpp"

namespace expanded::town_script {

// The commands.
enum : int {
    kGetPadDown = 1,
    kSetReturnCode = 3,
    kSetWorldCoord = 7,
    kInitialize = 8,
    kDrawExclamationMark = 10,
    kMapJump = 15,
    kSetDungeonFloor = 21,
    kGotoFpChange = 24,
    kGotoChangeEsa = 25,
    kGotoFishRanking = 26,
    kSetCurrentDir = 32,
    kLoadChrFile = 33,
    kLoadSync = 34,
    kLoadChara = 35,
    kClearVillagerBuff = 38,
    kClearEventBuff = 39,
    kActiveFileBuffer = 44,
    kLoadItemFile = 49,
    kLoadItem = 50,
    kLoadVillager = 57,
    kGetNpcPos = 131,
    kSetNpcMotion = 133,
    kSetNpcPos = 137,
    kSetNpcRot = 138,
    kGetNpcRot = 139,
    kNpcDraw = 140,
    kSetNpcScale = 147,
    kMesMake = 192,
    kMesClose = 193,
    kSetMesAutoset = 195,
    kSetMesShippo = 196,
    kSetMesPos = 197,
    kSetMesDrawSpeed = 198,
    kSetMesCursor = 199,
    kHobjFixParts = 320,
    kObjDraw = 323,
    kSetObjRot = 326,
    kSetCameraPos = 422,
    kSetCameraRef = 424,
    kSetCameraSpeed = 426,
    kResetCamera = 433,
    kResetCameraAngle = 436,
    kFadeIn = 500,
    kFadeOut = 501,
    kCheckFade = 502,
    kSSetMapFlag = 703,
    kSGetMapFlag = 704,
    kSItemCheck = 707,
    kSItemLost = 718,
    kLoadSndSync = 800,
    kLoadBgm = 801,
    kPlayBgm = 802,
    kPlaySe = 807,
    kLoadSpecialSe = 810,
    kPlaySpecialSe = 811,
    kGetApad = 903,
    kSetFishingEsa = 994,
    kExitFishing = 995,
    kInitFish = 996,
    kGotoFishing = 997,
    kLoadFishingData = 998,
    kLoadMainChara = 999,
    kOpenEscapeWindow = 1070, // Expanded's in a town, as the dungeons have it
};

// _GET_PADDOWN's bits (Cross after the game swaps it with Circle).
inline constexpr int kPadCross = 0x20, kPadUp = 0x1000, kPadDown = 0x4000;
// The message window the menus use: the town's event messages.
inline constexpr int kWindow = 1;
// The local a wait loop polls into.
inline constexpr int kGate = 1;

// A command with whole arguments; and the script's end, giving 0 back.
void Command(stb::Writer &w, int command, std::initializer_list<int> arguments = {});
void End(stb::Writer &w);

// local = the value push pushes.
void SetLocal(stb::Writer &w, int local, const std::function<void()> &push);

// while (poll(&gate) is busy) yield; _LOAD_SYNC is busy while non-zero, _CHECK_FADE until non-zero.
void WaitFor(stb::Writer &w, int poll, bool done_when_set);

// _SET_WORLD_COORD with no arguments: positions are the world's.
void WorldCoordinates(stb::Writer &w);
void CloseWindow(stb::Writer &w);

// A message in the open window, low as talk is, until Cross.
void ShowMessage(stb::Writer &w, int message, int pad);

// A command on a character (-1 the player) with float arguments.
void FloatCommand(stb::Writer &w, int command, int chara, std::initializer_list<float> values);

} // namespace expanded::town_script
