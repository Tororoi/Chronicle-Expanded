#include "expanded/debug/stage.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <format>
#include <fstream>
#include <functional>
#include <iterator>
#include <numbers>
#include <optional>
#include <sstream>
#include <unordered_set>
#include <utility>
#include <vector>

#include "btactstatus.hpp"
#include "btitem.hpp"
#include "camerafollow.hpp"
#include "character.hpp"
#include "dngstatusdata.hpp"
#include "dun/gameloop.hpp"
#include "dungeonmap.hpp"
#include "ebattle.hpp"
#include "edit.hpp"
#include "editground.hpp"
#include "editloop.hpp"
#include "editloop3.hpp"
#include "expanded/core/party.hpp"
#include "expanded/core/random.hpp"
#include "expanded/debug/enemy_roster.hpp"
#include "expanded/debug/event_log.hpp"
#include "expanded/dungeon/floor_grid.hpp"
#include "expanded/dungeon/shrine_floor.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/town/ally.hpp"
#include "expanded/town/baits.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "fishing.hpp"
#include "framevu1.hpp"
#include "itemdata.hpp"
#include "mainselect.hpp"
#include "mathutil.hpp"
#include "memcard.hpp"
#include "memorycardaccess.hpp"
#include "menu_inventory.hpp"
#include "monstorunit.hpp"
#include "npcharacter.hpp"
#include "runscript.hpp"
#include "savedata.hpp"
#include "userstatus.hpp"

namespace dc::game {
extern s32        gameTask;
extern CFrameVu1 *CharaFrame;
} // namespace dc::game

namespace expanded {

namespace {

constexpr int   kBackFloorStep = 60; // the step the back floor is gone onto, the floor in play
constexpr int   kWalkFrom = 10;      // the monster step the walk to a big room starts on
constexpr float kWalkStep = 10.0f;   // and how far it goes a step (further flings the player off stale collision)
constexpr int   kBigRoomCells = 9;
constexpr float kAway = 2000.0f; // where monsters not set out are sent

// How far in front of the member the stage's magic circle is set out.
constexpr float kCircleAhead = 40.0f;
// How far in front of the member the stage's chest is set out: its opening point, 8 nearer, within reach.
constexpr float kChestAhead = 12.0f;
// How far in front of a villager the player stands to talk to them.
constexpr float kVillagerDistance = 10.0f;
// Town frames waited for the villager before saying who is out instead.
constexpr int kVillagerWait = 60;

// The sub maps (gedit/s01-s42) by MapNo, and two that are fished.
constexpr int kFirstSubMap = 11;
constexpr int kLastSubMap = 52;
constexpr int kMapBrownboo = 14;
constexpr int kMapEastHarbor = 19;
constexpr int kMapDarkShrine = expanded::kShrineMap; // past the disc's own sub maps

// The game's clock runs 0-12, two hours a unit from 10:00; EdGetTime's periods are morning 8.5-11.5, day 11.5-2.5,
// evening 2.5-5.5 and night 5.5-8.5. A period by name starts half a unit in.
constexpr float kClockEnd = 12.0f;
constexpr float kMorning = 9.0f;
constexpr float kDay = 0.0f;
constexpr float kEvening = 3.0f;
constexpr float kNight = 6.0f;

// A fishing sign: its program pushes _LOAD_FISHING_DATA's number (an int constant, as the disc codes one).
constexpr int kConstInt = 1;
constexpr int kLoadFishingData = 998;
// The event the square button asks for while fishing: the bait change.
constexpr int kBaitEvent = 0x86;

std::optional<Stage> active;

// The stage's progress through a run.
struct Run {
    bool  entered = false; // the dungeon's entrance has taken the stage's floor
    bool  out = false;     // the member is out (or none was asked for)
    int   steps = 0;       // monster steps since
    bool  walking = false;
    float to[2] = {};
    bool  placed = false;
    bool  circled = false;     // the magic circle set out
    bool  chested = false;     // the chest set out
    bool  arrived = false;     // the stage's town in play
    bool  at_sign = false;     // the player stood at the fishing sign (or none asked for)
    bool  by_villager = false; // the player stood by the villager (or none asked for)
    int   villager_waits = 0;  // town frames the villager has not been out
    bool  bait_asked = false;  // the bait change asked for
    bool  bait_picked = false; // and the stage's bait picked in it
    bool  baited = false;      // and on the hook
};

Run run;

std::string_view Trim(std::string_view text) {
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t' || text.front() == '\r')) {
        text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r')) {
        text.remove_suffix(1);
    }
    return text;
}

template <typename T>
bool Number(std::string_view text, T &out) {
    const char *end = text.data() + text.size();
    auto [at, error] = std::from_chars(text.data(), end, out);
    return error == std::errc{} && at == end;
}

bool Flag(std::string_view text, bool &out) {
    if (text == "yes" || text == "true" || text == "1") {
        out = true;
        return true;
    }
    if (text == "no" || text == "false" || text == "0") {
        out = false;
        return true;
    }
    return false;
}

bool Character(std::string_view text, int &out) {
    constexpr std::string_view kNames[] = {"toan", "xiao", "goro", "ruby", "ungaga", "osmond"};
    for (int c = 0; c < static_cast<int>(std::size(kNames)); c++) {
        if (text == kNames[c]) {
            out = c;
            return true;
        }
    }
    return Number(text, out) && out >= CHARA_TOAN && out <= CHARA_OSMOND;
}

// A count or an item number: 0 or more.
bool Count(std::string_view text, int &out) {
    return Number(text, out) && out >= 0;
}

bool Text(std::string_view text, std::string &out) {
    out = std::string(text);
    return true;
}

bool Within(std::string_view text, int &out, int low, int high) {
    return Number(text, out) && out >= low && out <= high;
}

// A map by name or MapNo; the names are the towns' and two fishing maps'.
// "x y z yaw": the place a player stands in a town and the way they face.
bool Spot(std::string_view text, Stage &stage) {
    for (float &value : stage.stand) {
        text = Trim(text);
        const size_t end = std::min(text.find(' '), text.size());
        if (end == 0 || !Number(text.substr(0, end), value)) {
            return false;
        }
        text.remove_prefix(end);
    }
    stage.stands = true;
    return Trim(text).empty();
}

bool Town(std::string_view text, int &out) {
    constexpr std::pair<std::string_view, int> kNames[] = {
        {"norune",       TOWN_NORUNE      },
        {"matataki",     TOWN_MATATAKI    },
        {"queens",       TOWN_QUEENS      },
        {"muska_lacka",  TOWN_MUSKA_LACKA },
        {"yellow_drops", TOWN_YELLOW_DROPS},
        {"brownboo",     kMapBrownboo     },
        {"east_harbor",  kMapEastHarbor   },
        {"dark_shrine",  kMapDarkShrine   },
    };
    for (const auto &[name, map_no] : kNames) {
        if (text == name) {
            out = map_no;
            return true;
        }
    }
    return Within(text, out, TOWN_NORUNE, TOWN_COUNT - 1) || Within(text, out, kFirstSubMap, kLastSubMap);
}

// A time of day by its period (EdGetTime's), or the game's clock.
bool Time(std::string_view text, float &out) {
    constexpr std::pair<std::string_view, float> kPeriods[] = {
        {"morning",   kMorning},
        {"day",       kDay    },
        {"afternoon", kDay    },
        {"evening",   kEvening},
        {"dusk",      kEvening},
        {"night",     kNight  },
    };
    for (const auto &[name, time] : kPeriods) {
        if (text == name) {
            out = time;
            return true;
        }
    }
    return Number(text, out) && out >= 0.0f && out < kClockEnd;
}

// A bait the picker offers.
bool Bait(std::string_view text, int &out) {
    constexpr int kBaits[] = {ITEM_EVY, ITEM_MIMI, ITEM_PRICKLY, ITEM_THROBBING_CHERRY, ITEM_GOOEY_PEACH,
                              ITEM_BOMB_NUTS, ITEM_POISONOUS_APPLE, ITEM_MELLOW_BANANA, ITEM_CARROT, ITEM_POTATO_CAKE,
                              ITEM_MINON, ITEM_BATTAN, ITEM_PETITE_FISH};
    return Number(text, out) && (std::ranges::contains(kBaits, out) || ExtraBaitType(out) >= 0);
}

// Item and weapon numbers, comma-separated, as --give takes them.
bool Items(std::string_view text, std::string &out) {
    for (std::string_view rest = text; true;) {
        size_t comma = rest.find(',');
        int    item = 0;
        if (!Number(Trim(rest.substr(0, comma)), item) || item < 1 || item >= ITEM_WEAPON_END) {
            return false;
        }
        if (comma == std::string_view::npos) {
            break;
        }
        rest.remove_prefix(comma + 1);
    }
    out.clear();
    for (char c : text) {
        if (c != ' ' && c != '\t') {
            out += c;
        }
    }
    return true;
}

// A stage file's key, and how its value is read into a stage; false for a bad value.
struct Key {
    std::string_view name;
    bool (*read)(std::string_view value, Stage &stage);
};

constexpr Key kKeys[] = {
    {"roster",       [](std::string_view v, Stage &s) { return Text(v, s.roster); }                          },
    {"slot",         [](std::string_view v, Stage &s) { return Count(v, s.slot) && s.slot >= 1; }            },
    {"dungeon",      [](std::string_view v, Stage &s) { return Within(v, s.dungeon, 0, 6); }                 },
    {"floor",        [](std::string_view v, Stage &s) { return Count(v, s.floor); }                          },
    {"character",    [](std::string_view v, Stage &s) { return Character(v, s.character); }                  },
    {"weapon",       [](std::string_view v, Stage &s) { return Count(v, s.weapon); }                         },
    {"attack",       [](std::string_view v, Stage &s) { return Count(v, s.attack); }                         },
    {"life",         [](std::string_view v, Stage &s) { return Count(v, s.life); }                           },
    {"whp",          [](std::string_view v, Stage &s) { return Count(v, s.whp); }                            },
    {"sphere",       [](std::string_view v, Stage &s) { return Count(v, s.sphere); }                         },
    {"seed",         [](std::string_view v, Stage &s) { return Number(v, s.seed) && s.seed >= 0; }           },
    {"place",        [](std::string_view v, Stage &s) { return Count(v, s.place); }                          },
    {"distance",     [](std::string_view v, Stage &s) { return Number(v, s.distance) && s.distance >= 0.0f; }},
    {"spread",       [](std::string_view v, Stage &s) { return Number(v, s.spread); }                        },
    {"angle",        [](std::string_view v, Stage &s) { return Number(v, s.angle); }                         },
    {"place_kind",   [](std::string_view v, Stage &s) { return Count(v, s.place_kind); }                     },
    {"place_after",  [](std::string_view v, Stage &s) { return Count(v, s.place_after); }                    },
    {"big_room",     [](std::string_view v, Stage &s) { return Flag(v, s.big_room); }                        },
    {"back_floor",   [](std::string_view v, Stage &s) { return Flag(v, s.back_floor); }                      },
    {"keep_alive",   [](std::string_view v, Stage &s) { return Flag(v, s.keep_alive); }                      },
    {"circle",       [](std::string_view v, Stage &s) { return Within(v, s.circle, 0, 9); }                  },
    {"town",         [](std::string_view v, Stage &s) { return Town(v, s.town); }                            },
    {"fishing_spot", [](std::string_view v, Stage &s) { return Count(v, s.fishing_spot); }                   },
    {"event_point",  [](std::string_view v, Stage &s) { return Count(v, s.event_point); }                    },
    {"villager",     [](std::string_view v, Stage &s) { return Count(v, s.villager); }                       },
    {"stand",        [](std::string_view v, Stage &s) { return Spot(v, s); }                                 },
    {"bait",         [](std::string_view v, Stage &s) { return Bait(v, s.bait); }                            },
    {"time",         [](std::string_view v, Stage &s) { return Time(v, s.time); }                            },
    {"give",         [](std::string_view v, Stage &s) { return Items(v, s.give); }                           },
    {"chest",        [](std::string_view v, Stage &s) { return Count(v, s.chest); }                          },
};

// One key's value into stage; false for an unknown key or a bad value.
bool Set(std::string_view key, std::string_view value, Stage &stage) {
    for (const Key &known : kKeys) {
        if (key == known.name) {
            return known.read(value, stage);
        }
    }
    return false;
}

// Puts weapon_no in the hand of chara at its maximum attack, or at attack, with whp of its WHP left (its full WHP at -1).
void Arm(int chara, int weapon_no, int attack, int whp) {
    WEAPON_HAVE *weapon = EquippedWeapon(*UserStatus, chara);
    if (weapon == nullptr) {
        return;
    }
    WepDataListToHaveCopy(weapon_no, weapon);
    weapon->attack = attack >= 0 ? attack : GetWeaponData(weapon_no)->attack_max;
    if (whp >= 0) {
        weapon->durability_f = static_cast<float>(std::min(whp, static_cast<int>(weapon->durability)));
    }
}

void SetPlayerAt(float x, float z) {
    CharaMain.SetPosition(x, CharaMain.pos[1], z);
    if (CharaFrame != nullptr) {
        CharaFrame->SetPosition(x, CharaMain.pos[1], z);
    }
}

// The middle of the nearest room of at least kBigRoomCells cells; false when the floor has none.
bool NearestBigRoom(float *to) {
    if (NowDngMap == nullptr) {
        return false;
    }
    float best = -1.0f;
    for (int r = 0; r < NowDngMap->room_num; r++) {
        const ROOM_INFO &room = NowDngMap->rooms[r];
        if (room.width * room.height < kBigRoomCells) {
            continue;
        }
        float x = 0.0f, z = 0.0f;
        RoomMiddle(room, &x, &z);
        float distance = std::hypot(x - CharaMain.pos[0], z - CharaMain.pos[2]);
        if (best < 0.0f || distance < best) {
            best = distance;
            to[0] = x;
            to[1] = z;
        }
    }
    return best >= 0.0f;
}

void Walk() {
    float dx = run.to[0] - CharaMain.pos[0], dz = run.to[1] - CharaMain.pos[2];
    float distance = std::hypot(dx, dz);
    float k = distance > kWalkStep ? kWalkStep / distance : 1.0f;
    SetPlayerAt(CharaMain.pos[0] + dx * k, CharaMain.pos[2] + dz * k);
    run.walking = distance > kWalkStep;
}

// The stage's monsters set out in front of the member (at the stage's life), every other one in play sent away (one in
// a chest stays).
void Place(const Stage &stage) {
    CMonstorUnit &unit = *NowMonstorUnit;
    MonsterSet    placed = 0;
    int           n = 0;
    for (int m = 0; m < static_cast<int>(std::size(unit.monster)) && n < stage.place; m++) {
        const MONSTOR &monster = unit.monster[m];
        if (monster.state == -1 || monster.revealed != -1) {
            continue;
        }
        if (stage.place_kind >= 0 && ModelKind(monster.base_model) != stage.place_kind) {
            continue;
        }
        float offset = (static_cast<float>(n) - static_cast<float>(stage.place - 1) * 0.5f) * stage.spread;
        float a = CharaMain.rotation.y + stage.angle + offset;
        unit.chara[m][0].SetPosition(CharaMain.pos[0] + stage.distance * std::sin(a), CharaMain.pos[1],
                                     CharaMain.pos[2] + stage.distance * std::cos(a));
        if (stage.life >= 0) {
            unit.monster[m].hp = std::min(stage.life, static_cast<int>(unit.monster[m].max_hp));
        }
        placed |= MonsterBit(m);
        n++;
    }
    for (int m = 0; m < static_cast<int>(std::size(unit.monster)); m++) {
        if (unit.monster[m].state != -1 && unit.monster[m].revealed == -1 && (placed & MonsterBit(m)) == 0) {
            unit.chara[m][0].SetPosition(CharaMain.pos[0] + kAway, CharaMain.pos[1], CharaMain.pos[2] + kAway);
        }
    }
}

// The floor's first magic circle, set to the stage's kind and moved in front of the member, waiting to be stepped on.
void SetOutCircle(const Stage &stage) {
    MAP_TRAP_CIRCLE &circle = NowDngMap->trap_circle[0];
    float            a = CharaMain.rotation.y;
    circle.pos[0] = CharaMain.pos[0] + kCircleAhead * std::sin(a);
    circle.pos[1] = CharaMain.pos[1];
    circle.pos[2] = CharaMain.pos[2] + kCircleAhead * std::cos(a);
    circle.pos[3] = 1.0f;
    circle.state = 1;
    circle.kind = stage.circle;
    circle.timer = 0.0f;
}

// The floor's first closed small chest given the stage's item and set out kChestAhead behind the member's position
// along -z (a chest faces +z, its opening point 8 in front of it), the member turned to face it; false when the floor
// has none.
bool SetOutChest(const Stage &stage) {
    CDungeonMap &map = *NowDngMap;
    for (int b = 0; b < static_cast<int>(std::size(map.boxes)); b++) {
        TREASURE_BOX &box = map.boxes[b];
        if (box.used == 0 || box.closed == 0 || box.kind != TREASURE_BOX_SMALL) {
            continue;
        }
        box.item_no = stage.chest;
        box.trap_no = 0;
        box.pos[0] = CharaMain.pos[0];
        box.pos[1] = CharaMain.pos[1];
        box.pos[2] = CharaMain.pos[2] - kChestAhead;
        box.pos[3] = 1.0f;
        for (DUNGEON_EVENT &event : map.events) {
            if (event.kind == DNG_EVENT_TREASURE_BOX && event.index == b) {
                event.origin_x = static_cast<int>(box.pos[0]);
                event.origin_z = static_cast<int>(box.pos[2]);
                event.pos[0] = box.pos[0];
                event.pos[1] = box.pos[1];
                event.pos[2] = box.pos[2] + 8.0f;
            }
        }
        CharaMain.SetRotation(0.0f, std::numbers::pi_v<float>, 0.0f);
        return true;
    }
    return false;
}

// The floor in play with no action or event running: when a member can be brought out.
bool InPlay() {
    return gameTask == GAME_TASK_PLAY && BtGameModeFlag == BT_GAME_MODE_PLAY && BtEventMode == 0 &&
           BtActStatus.action_on == 0;
}

// The town's event program for label: whether it reaches _LOAD_FISHING_DATA, as a fishing sign's does.
bool LoadsFishing(int label) {
    const CRunScript &script = EdEventScript;
    if (script.prog == nullptr) {
        return false;
    }
    const char                      *base = reinterpret_cast<const char *>(script.prog);
    const auto                      *entry = reinterpret_cast<const RS_PROGDATA *>(base + script.prog->prog);
    std::vector<const char *>        pending;
    std::unordered_set<const char *> seen;
    for (int i = 0; i < script.prog->prog_num; i++) {
        if (entry[i].no == label) {
            pending.push_back(base + entry[i].func);
        }
    }
    // A function runs from its address to the first word that is no opcode.
    constexpr int kMostInstructions = 20000;
    while (!pending.empty()) {
        const char *record = pending.back();
        pending.pop_back();
        if (!seen.insert(record).second) {
            continue;
        }
        int address = 0;
        std::memcpy(&address, record, sizeof(address));
        if (address < 0) {
            continue;
        }
        const auto *pc = reinterpret_cast<const vmcode_t *>(script.code + address);
        for (int n = 0; n < kMostInstructions && pc->op >= RS_OP_LOAD && pc->op <= RS_OP_COS; n++, pc++) {
            if (pc->op == RS_OP_CALL) {
                pending.push_back(script.code + pc->arg2);
            } else if (pc->op == RS_OP_PUSH_CONST && pc->arg1 == kConstInt && pc->arg2 == kLoadFishingData) {
                return true;
            }
        }
    }
    return false;
}

// Where the town's nth event point whose label matches is, in its event points' order: where the player triggers it.
bool EventPoint(const std::function<bool(int)> &matches, int nth, float *position) {
    const ED_MOVE_CHARA_INFO &info = EdMoveCharaInfo;
    for (int i = 0, found = 0; i < info.point_count; i++) {
        ED_EVENT_POINT &point = info.points[i];
        if (point.enabled == 0 || point.event_type != ED_EVENT_POINT_EVENT || !matches(point.side) || found++ < nth) {
            continue;
        }
        sceVu0FVECTOR rotation;
        sceVu0CopyVector(position, point.position);
        CMapObject *object = point.parts_no >= 0 ? pEditGround->GetPartsObject(point.parts_no) : point.map_object;
        if (object != nullptr) {
            GetPosRot(object, position, rotation);
        }
        return true;
    }
    return false;
}

// The player stood on the event point, facing the way they came from the town's entrance, the camera behind.
bool StandAt(const std::function<bool(int)> &matches, int nth) {
    sceVu0FVECTOR sign;
    if (!EventPoint(matches, nth, sign)) {
        return false;
    }
    sceVu0FVECTOR position = {sign[0], sign[1], sign[2], 1.0f};
    sceVu0FVECTOR rotation = {0.0f, std::atan2(sign[0] - Chara->pos[0], sign[2] - Chara->pos[2]), 0.0f, 0.0f};
    Chara->SetPosition(position);
    Chara->SetRotation(rotation);
    MainCamera.FollowOn();
    MainCamera.SetAngleSoon(AngleLimit(rotation[1] + std::numbers::pi_v<float>));
    MainCamera.SetFollow(position[0], position[1] + Chara->body_height - 3.0f, position[2]);
    EdInitCameraParam(&MainCamera);
    MainCamera.Step(-1);
    return true;
}

// Stands the player at a stage's spot, facing its way, the camera behind them.
void StandAt(const float *spot) {
    sceVu0FVECTOR position = {spot[0], spot[1], spot[2], 1.0f};
    sceVu0FVECTOR rotation = {0.0f, AngleLimit(spot[3]), 0.0f, 0.0f};
    Chara->SetPosition(position);
    Chara->SetRotation(rotation);
    MainCamera.FollowOn();
    MainCamera.SetAngleSoon(AngleLimit(rotation[1] + std::numbers::pi_v<float>));
    MainCamera.SetFollow(position[0], position[1] + Chara->body_height - 3.0f, position[2]);
    EdInitCameraParam(&MainCamera);
    MainCamera.Step(-1);
}

// Stands the player kVillagerDistance in front of the villager, facing them; false while they are not in the town.
bool StandBy(int villager) {
    for (CNPCharacter &npc : EdVillager) {
        if (npc.villager_id != villager || npc.CheckDraw() == 0) {
            continue;
        }
        const float   yaw = npc.rotation.y;
        sceVu0FVECTOR position = {npc.pos[0] + kVillagerDistance * std::sin(yaw), npc.pos[1],
                                  npc.pos[2] + kVillagerDistance * std::cos(yaw), 1.0f};
        sceVu0FVECTOR rotation = {0.0f, AngleLimit(yaw + std::numbers::pi_v<float>), 0.0f, 0.0f};
        Chara->SetPosition(position);
        Chara->SetRotation(rotation);
        MainCamera.FollowOn();
        MainCamera.SetAngleSoon(AngleLimit(rotation[1] + std::numbers::pi_v<float>));
        MainCamera.SetFollow(position[0], position[1] + Chara->body_height - 3.0f, position[2]);
        EdInitCameraParam(&MainCamera);
        MainCamera.Step(-1);
        return true;
    }
    return false;
}

// The bait put in the bag when it lacks one.
void GiveBait(int bait) {
    CDngStatusData &status = *SaveData->GetDngStatus();
    if (status.SearchItemIndexNo(bait) < 0) {
        status.GetItem(bait, 0);
    }
}

} // namespace

bool ParseStage(std::string_view text, Stage &stage, std::string *why) {
    Stage parsed;
    int   line_no = 0;
    while (!text.empty()) {
        size_t           end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        line_no++;
        if (size_t hash = line.find('#'); hash != std::string_view::npos) {
            line = line.substr(0, hash);
        }
        line = Trim(line);
        if (line.empty()) {
            continue;
        }
        size_t equals = line.find('=');
        if (equals == std::string_view::npos) {
            if (why != nullptr) {
                *why = std::format("line {}: no '=' in \"{}\"", line_no, line);
            }
            return false;
        }
        std::string_view key = Trim(line.substr(0, equals));
        std::string_view value = Trim(line.substr(equals + 1));
        if (!Set(key, value, parsed)) {
            if (why != nullptr) {
                *why = std::format("line {}: bad {} \"{}\"", line_no, key, value);
            }
            return false;
        }
    }
    const char *mixed = nullptr;
    if (parsed.town >= 0 && parsed.dungeon >= 0) {
        mixed = "a dungeon and a town";
    } else if (parsed.town < 0 && parsed.fishing_spot >= 0) {
        mixed = "a fishing_spot with no town";
    } else if (parsed.town < 0 && parsed.event_point >= 0) {
        mixed = "an event_point with no town";
    } else if (parsed.fishing_spot >= 0 && parsed.event_point >= 0) {
        mixed = "a fishing_spot and an event_point";
    } else if (parsed.town < 0 && parsed.villager >= 0) {
        mixed = "a villager with no town";
    } else if (parsed.villager >= 0 && (parsed.fishing_spot >= 0 || parsed.event_point >= 0)) {
        mixed = "a villager and a fishing_spot or event_point";
    } else if (parsed.stands && (parsed.town < 0 || parsed.fishing_spot >= 0 || parsed.event_point >= 0 || parsed.villager >= 0)) {
        mixed = "a stand with no town, or with a fishing_spot, event_point or villager";
    } else if (parsed.town < 0 && parsed.bait >= 0) {
        mixed = "a bait with no town";
    }
    if (mixed != nullptr) {
        if (why != nullptr) {
            *why = mixed;
        }
        return false;
    }
    stage = parsed;
    return true;
}

bool SetStage(const char *path, std::string *why) {
    StageReset();
    if (path == nullptr || *path == '\0') {
        active.reset();
        return true;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        if (why != nullptr) {
            *why = "cannot be read";
        }
        return false;
    }
    std::ostringstream text;
    text << file.rdbuf();
    Stage stage;
    if (!ParseStage(text.str(), stage, why)) {
        return false;
    }
    if (std::string refused; !stage.roster.empty() && !SetDebugRoster(stage.roster, &refused)) {
        if (why != nullptr) {
            *why = std::format("roster {}: {}", stage.roster, refused);
        }
        return false;
    }
    if (stage.seed >= 0) {
        SeedModRandom(static_cast<unsigned>(stage.seed));
    }
    active = stage;
    return true;
}

const Stage *ActiveStage() {
    return active ? &*active : nullptr;
}

bool StageLoadSave() {
    if (!active || (active->dungeon < 0 && active->town < 0)) {
        return true;
    }
    McAccess.InitForMC();
    if (McAccess.LoadFromMc(active->slot - 1) != 1) {
        return false;
    }
    if (active->time >= 0.0f) {
        SaveData->SetNowTime(active->time);
    }
    return true;
}

int StageEntranceFloor(int otherwise) {
    if (!active || active->floor < 0 || run.entered) {
        return otherwise;
    }
    run.entered = true;
    return active->floor;
}

void StageStatusReady() {
    if (!active || UserStatus == nullptr) {
        return;
    }
    int chara = active->character >= 0 ? active->character : CHARA_TOAN;
    if (active->weapon >= 0) {
        Arm(chara, active->weapon, active->attack, active->whp);
    }
    if (active->sphere >= 0) {
        Arm(CHARA_XIAO, ITEM_WEAPON_SUPER_STEVE, active->attack, active->whp);
        if (WEAPON_HAVE *steve = EquippedWeapon(*UserStatus, CHARA_XIAO); steve != nullptr) {
            steve->attach[0].item_no = ITEM_ATTACH_SYNTHESIS_SPHERE;
            steve->attach[0].sphere_weapon_no = static_cast<s16>(active->sphere);
        }
    }
}

void StageFrame() {
    if (!active || run.out || UserStatus == nullptr) {
        return;
    }
    if (active->character < 0 || UserStatus->cur_chara == active->character) {
        run.out = true;
        LogEvent("stage", "\"step\":\"out\"");
        return;
    }
    if (!InPlay()) {
        return;
    }
    if (UserStatus->party_size <= active->character) {
        std::fprintf(stderr, "stage: the save's party has no character %d\n", active->character);
        run.out = true;
        return;
    }
    selectChrUnit(active->character, 0);
    run.out = true;
    LogEvent("stage", "\"step\":\"out\"");
}

void StageStep() {
    if (!active || !run.out || UserStatus == nullptr) {
        return;
    }
    if (active->keep_alive) {
        for (int c = 0; c < kPartyMembers; c++) {
            UserStatus->hp[c] = UserStatus->next_hp[c] = UserStatus->max_hp[c];
        }
    }
    run.steps++;
    if (active->back_floor && run.steps == kBackFloorStep && BtUraDongeon == 0) {
        // As a back floor's door takes the player through.
        gameTask = GAME_TASK_URA_SWAP;
        LogEvent("stage", "\"step\":\"back_floor\"");
    }
    if (active->big_room && run.steps == kWalkFrom) {
        run.walking = NearestBigRoom(run.to);
    }
    if (run.walking) {
        Walk();
        if (!run.walking) {
            LogEvent("stage", "\"step\":\"walked\"");
        }
    }
    bool due = active->place > 0 && !run.placed && run.steps >= active->place_after && !run.walking;
    if (due && NowMonstorUnit != nullptr) {
        Place(*active);
        run.placed = true;
        LogEvent("stage", "\"step\":\"placed\"");
    }
    bool chest_due = active->chest >= 0 && !run.chested && run.steps >= active->place_after && !run.walking;
    if (chest_due && NowDngMap != nullptr) {
        run.chested = true;
        LogEvent("stage", SetOutChest(*active) ? "\"step\":\"chest\"" : "\"step\":\"no chest\"");
    }
    bool circle_due = active->circle >= 0 && !run.circled && run.steps >= active->place_after && !run.walking;
    if (circle_due && NowDngMap != nullptr) {
        SetOutCircle(*active);
        run.circled = true;
        LogEvent("stage", "\"step\":\"circle\"");
    }
}

void StageTownStep() {
    if (!active || active->town < 0 || MapNo != active->town || Chara == nullptr) {
        return;
    }
    if (!run.arrived) {
        run.arrived = true;
        run.at_sign = active->fishing_spot < 0 && active->event_point < 0 && !active->stands;
        run.by_villager = active->villager < 0;
        if (active->bait >= 0) {
            GiveBait(active->bait);
        }
        // The member walks the town from the next walking frame, as the party menu's commit has it.
        if (active->character >= 0 && !TownAllyCommit(active->character, SaveData->GetDngStatus()->party_size)) {
            std::fprintf(stderr, "stage: character %d cannot walk map %d\n", active->character, MapNo);
        }
        LogEvent("stage", "\"step\":\"town\"");
    }
    if (!run.at_sign && active->stands) {
        run.at_sign = true;
        StandAt(active->stand);
        LogEvent("stage", "\"step\":\"at_spot\"");
    }
    if (!run.at_sign) {
        run.at_sign = true;
        if (active->event_point >= 0 && StandAt([](int label) { return label == active->event_point; }, 0)) {
            LogEvent("stage", "\"step\":\"at_point\"");
        } else if (active->fishing_spot >= 0 && StandAt(LoadsFishing, active->fishing_spot)) {
            LogEvent("stage", "\"step\":\"at_sign\"");
        } else {
            std::fprintf(stderr, "stage: map %d has no fishing sign %d or event point %d\n", MapNo, active->fishing_spot,
                         active->event_point);
        }
    }
    if (!run.by_villager && StandBy(active->villager)) {
        run.by_villager = true;
        LogEvent("stage", "\"step\":\"at_villager\"");
    } else if (!run.by_villager && ++run.villager_waits == kVillagerWait) {
        std::string out;
        for (CNPCharacter &npc : EdVillager) {
            out += std::format(" {}{}", npc.villager_id, npc.CheckDraw() != 0 ? "" : "(hidden)");
        }
        std::fprintf(stderr, "stage: villager %d is not out in map %d; out:%s\n", active->villager, MapNo, out.c_str());
    }
    ED_MOVE_CHARA_INFO &info = EdMoveCharaInfo;
    bool                standing = info.fishing != 0 && chara_fishing == ED_FISHING_STAND && info.event_no < 0 && info.system_event_no < 0;
    if (active->bait >= 0 && !run.bait_asked && standing) {
        // As the square button asks for it.
        info.event_no = kBaitEvent;
        info.acted = true;
        Chara->SetMotion(0, 0);
        run.bait_asked = true;
    }
    if (run.bait_asked && !run.baited && FishingGetEsaItemNo() == active->bait) {
        run.baited = true;
        LogEvent("stage", std::format("\"step\":\"bait\",\"item\":{}", active->bait));
    }
}

bool StagePickBait(RS_STACKDATA *choice) {
    if (!active || !run.bait_asked || run.bait_picked) {
        return false;
    }
    run.bait_picked = true;
    // As the picker takes it: out of its bag slot.
    ITEM_PACK &pack = SaveData->GetDngStatus()->item_pack;
    for (int i = 0; i < pack.num; i++) {
        if (pack.item[i] == active->bait) {
            pack.item[i] = 0;
            choice->i = active->bait;
            ListBaitForScript(choice, active->bait);
            return true;
        }
    }
    std::fprintf(stderr, "stage: the bag has no bait %d\n", active->bait);
    return false;
}

void StageReset() {
    run = {};
}

} // namespace expanded
