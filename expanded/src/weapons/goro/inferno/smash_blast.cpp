#include "expanded/weapons/goro/inferno/smash_blast.hpp"

#include <cstdio>

#include "bt_shot_effect.hpp"
#include "expanded/data/pink_fire.hpp"
#include "expanded/dungeon/shot_effects.hpp"
#include "expanded/weapons/goro/big_hammer.hpp"
#include "expanded/weapons/goro/inferno.hpp"
#include "expanded/weapons/goro/smash_impact.hpp"
#include "itemdata.hpp"
#include "shot_effect.hpp"

namespace expanded {

namespace {

// Its one clip playing once where it is put, no flight and no hit.
// clang-format off
BT_SHOT_EFFECT blast = {"zibaku_f2", 0, 0, {}, {}, -1, 0, 0, 3, 0, {0, -1, -1, -1}, 0, {0, 0}, 1.0f, 0, {-1, -1, -1, -1}};
BT_SHOT_EFFECT pink = {"zibaku_f2", 0, 0, {}, {}, -1, 0, 0, 3, 0, {0, -1, -1, -1}, 0, {0, 0}, 1.0f, 0, {-1, -1, -1, -1}};
// clang-format on

[[maybe_unused]] const bool kRegistered =
    (RegisterWeaponShotEffect(ITEM_WEAPON_INFERNO, WeaponShotForm::Weapon, &blast, kSmashBlasts, kSmashBlastPack),
     RegisterWeaponShotEffect(ITEM_WEAPON_INFERNO, WeaponShotForm::Sphere, &blast, kSmashBlasts, kSmashBlastPack),
     RegisterWeaponShotEffect(ITEM_WEAPON_SATAN_S_AX, WeaponShotForm::Sphere, &pink, kSmashBlasts, kPinkBlastFile), true);

} // namespace

BT_SHOT_EFFECT *SmashBlastEffect() {
    return &blast;
}

bool SmashBlastAt(const float *at, BlastLook look, float size) {
    int index = ShotEffectIndex(look == BlastLook::kPink ? &pink : &blast);
    if (index < 0) {
        std::fprintf(stderr, "inferno: no blast, not loaded on this floor\n");
        return false;
    }
    CSHOT_EFFECT *blasts = ShotEffectAt(index);
    int           shot = SpawnStill(*blasts, at);
    if (shot < 0) {
        return false;
    }
    blasts->chara[shot].SetScale(kSmashBlastScale * size, kSmashBlastScale * size, kSmashBlastScale * size);
    return true;
}

void InfernoImpact(CSHOT_EFFECT &effect, int slot, const float *at) {
    if (!InfernoWielded() || slot < 0 || !SmashBlastAt(at, BlastLook::kOrange, BigHammerScale())) {
        return;
    }
    HideSmashImpact(effect, slot, kSmashShockwaveRadius);
}

} // namespace expanded
