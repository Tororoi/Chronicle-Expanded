#include "expanded/weapons/goro/smash_impact.hpp"

#include <iterator>

#include "collisiondata.hpp"
#include "expanded/enemies/enemy_events.hpp"
#include "shot_effect.hpp"

namespace expanded {

namespace {

CSHOT_EFFECT *hidden = nullptr;
int           hidden_slot = -1;
float         hidden_reach = kSmashReach;

[[maybe_unused]] const bool kListening = (AddEnemyFloorListener(SmashImpactReset), true);

} // namespace

void HideSmashImpact(CSHOT_EFFECT &effect, int slot, float reach) {
    if (slot < 0 || slot >= static_cast<int>(std::size(effect.chara))) {
        return;
    }
    effect.chara[slot].SetScale(0.0f, 0.0f, 0.0f);
    hidden = &effect;
    hidden_slot = slot;
    hidden_reach = reach;
}

bool SmashImpactHidden(const CSHOT_EFFECT &effect, int slot) {
    return &effect == hidden && slot == hidden_slot;
}

void SmashImpactHit(const CSHOT_EFFECT &effect, int slot, COLLISION_HIT &hit) {
    if (SmashImpactHidden(effect, slot)) {
        hit.radius = hidden_reach;
    }
}

void SmashImpactStep() {
    if (hidden != nullptr && hidden->active[hidden_slot] == 0) {
        // Its slot done: whatever plays there next is seen.
        hidden->chara[hidden_slot].SetScale(1.0f, 1.0f, 1.0f);
        SmashImpactReset();
    }
}

void SmashImpactReset() {
    hidden = nullptr;
    hidden_slot = -1;
}

} // namespace expanded
