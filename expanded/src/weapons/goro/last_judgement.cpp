#include "expanded/weapons/goro/last_judgement.hpp"

#include <array>
#include <iterator>
#include <map>

#include "collisiondata.hpp"
#include "dun/gameloop.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "expanded/status/confuse_state.hpp"
#include "expanded/weapons/super_steve.hpp"
#include "itemdata.hpp"
#include "monstorunit.hpp"
#include "userstatus.hpp"

namespace expanded {

namespace {

constexpr int kHalvesLife = 0x80000; // COLLISION_HIT::flags: the hit takes half the player's most life

// What each party member was dealt on this floor, by the name of the monsters that dealt it.
std::array<std::map<int, int>, std::size(decltype(CUserStatus::max_hp){})> owed;

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(CondemnationReset), true);

} // namespace

bool CondemnationActive() {
    return WeaponActive(ITEM_WEAPON_LAST_JUDGEMENT) || WeaponActive(ITEM_WEAPON_INFERNO);
}

int CondemnationOwed(int chara, int name_no) {
    if (chara < 0 || chara >= static_cast<int>(owed.size())) {
        return 0;
    }
    auto dealt = owed[chara].find(name_no);
    return dealt != owed[chara].end() ? dealt->second : 0;
}

void CondemnationPlayerHit(bool blocked, const COLLISION_HIT &hit) {
    // The reactions that hurt (BtCheckDamageProc); it ignores any other.
    bool hurts = hit.kind >= 2 && hit.kind <= 4;
    int  attacker = confuse::Attacker(hit);
    if (blocked || !hurts || attacker < 0 || NowMonstorUnit == nullptr || UserStatus == nullptr) {
        return;
    }
    int chara = UserStatus->cur_chara;
    int name_no = NowMonstorUnit->monster[attacker].name_no;
    int damage = (hit.flags & kHalvesLife) != 0 ? UserStatus->max_hp[chara] / 2 : hit.damage;
    if (name_no > 0 && damage > 0) {
        owed[chara][name_no] += damage;
    }
}

int CondemnationAmount(const CMonstorUnit &unit, int monster, const COLLISION_HIT &hit, int amount) {
    // The wielder's own weapon hits: they carry its anti-monster table. One that does nothing to the monster still does.
    bool wielders = hit.vs_monster != nullptr && UserStatus != nullptr && hit.owner == UserStatus->cur_chara;
    if (!wielders || amount <= 0 || !CondemnationActive()) {
        return amount;
    }
    return amount + CondemnationOwed(hit.owner, unit.monster[monster].name_no);
}

void CondemnationReset() {
    for (std::map<int, int> &dealt : owed) {
        dealt.clear();
    }
}

} // namespace expanded
