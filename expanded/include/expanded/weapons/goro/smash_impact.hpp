#pragma once

namespace dc::game {
class CSHOT_EFFECT;
struct COLLISION_HIT;
} // namespace dc::game

namespace expanded {

// Goro's charge attack's impact (c06a_tameex, kSmashReach about it) behind another effect, which a hammer shows in its
// place: the impact's own model hidden until its slot is done, its shake and kick as ever, and its shockwave's reach as
// given (before the hammer's own size: big_hammer.hpp). The Inferno's blast (inferno/smash_blast.hpp) and the Gaia
// Hammer's burst (gaia_hammer.hpp) take its place.
inline constexpr float kSmashReach = 15.0f;

void HideSmashImpact(CSHOT_EFFECT &effect, int slot, float reach);
bool SmashImpactHidden(const CSHOT_EFFECT &effect, int slot);

// Hooks: a shot effect planting its hit (ShotEffectHitSet); a step; the floor changed (tests too).
void SmashImpactHit(const CSHOT_EFFECT &effect, int slot, COLLISION_HIT &hit);
void SmashImpactStep();
void SmashImpactReset();

} // namespace expanded
